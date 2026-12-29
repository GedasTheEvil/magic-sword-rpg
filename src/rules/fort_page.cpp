#include "fort_page.h"

#include "fort.h"
#include "party_tables.h"
#include "rest.h"
#include "../world/game_time.h"
#include "../world/links.h"
#include "../world/map_stages.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cctype>
#include <format>

namespace {

using Kind = TalkOption::Kind;

bool runsFort(const Talker& talker) {
	return talker.talk != nullptr && talker.talk->steward && talker.fort.text != nullptr &&
		   talker.fort.works != nullptr;
}

const PlotWork& workOn(const Talker& talker, const std::string& plot) {
	static const PlotWork NONE;
	const auto it = talker.fort.works->find(plot);
	return it == talker.fort.works->end() ? NONE : it->second;
}

// "Village west: The tavern, 12 days"
std::string plotTitle(const Tables& tables, const Talker& talker, const PlacedPlot& plot) {
	const PlotWork& work = workOn(talker, plot.id);
	std::string name = displayName(plot.id) + ": ";
	const std::string building = work.building.empty() ? std::string{} : buildingName(tables, work.building);
	switch (plotState(work, talker.fort.day)) {
	case PlotState::Ruin:
		return name + "a ruin";
	case PlotState::Scaffold:
		return name + std::format("{}, {} days", building, work.readyDay - talker.fort.day);
	case PlotState::Built:
		return name + building;
	case PlotState::Burnt:
		return name + building + ", burnt";
	}
	return name;
}

const PlacedPlot* plotOf(const Talker& talker) {
	const auto it = std::ranges::find(talker.fort.text->plots, talker.fort.plot, &PlacedPlot::id);
	return it == talker.fort.text->plots.end() ? nullptr : &*it;
}

// "Arms, armour, repair. It wants a smith.": who is to be found, until somebody is won.
std::string givesText(const FortRow& row, const Party& party) {
	if (row.wants.empty() || party.fort.keepers.contains(row.building))
		return row.gives;
	return row.gives + " It wants " + row.wants + ".";
}

// Something of the party's choice stands or lies there.
bool canPullDown(const Talker& talker, const PlacedPlot& plot) {
	const PlotState state = plotState(workOn(talker, plot.id), talker.fort.day);
	return plot.fixed.empty() && (state == PlotState::Built || state == PlotState::Burnt);
}

TalkAct toMenu(TalkMenu menu, std::string plot = {}, std::string message = {}) {
	TalkAct act{TalkAct::Then::Menu, {}, std::move(message)};
	act.menu = menu;
	act.plot = std::move(plot);
	return act;
}

TalkAct order(
	const TalkOption& option,
	const Talker& talker,
	Party& party,
	const Tables& tables,
	const PartyTables& partyTables
) {
	const FortDesk& desk = talker.fort;
	FortOrder done = orderFort(partyTables, tables, party, *desk.text, *desk.works, desk.plot, option.id, desk.day);
	if (!done.done)
		return {TalkAct::Then::Stay, {}, done.message};
	// The tent goes from under the talk as its plot is taken: outside with everybody.
	const PlacedPlot* plot = plotOf(talker);
	TalkAct act = plot != nullptr && !plot->camp.empty() ? TalkAct{TalkAct::Then::Leave, {}, done.message}
														 : toMenu(TalkMenu::Fort, {}, done.message);
	act.said = std::move(done.said);
	act.built = desk.plot;
	return act;
}

} // namespace

void addSteward(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const PartyTables& partyTables
) {
	if (!runsFort(talker))
		return;
	if (talker.house == FORT_DWELLING) {
		options.push_back({Kind::Storage, {}, "The storage chest"});
		options.push_back({Kind::Rest, {}, "Sleep here"});
	}
	if (hasEngineers(party))
		options.push_back({Kind::Fort, {}, "The buildings"});
	if (party.fort.chest > 0 || weeklyTaxes(partyTables, *talker.fort.works, talker.fort.day) > 0) {
		TalkOption taxes{Kind::Taxes, {}, "No taxes in the chest yet"};
		taxes.enabled = party.fort.chest > 0;
		if (taxes.enabled)
			taxes.title = std::format("Take the taxes: {} gold", party.fort.chest);
		options.push_back(std::move(taxes));
	}
}

std::vector<TalkOption> fortOptions(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	TalkMenu menu
) {
	std::vector<TalkOption> out;
	if (!runsFort(talker))
		return out;
	const FortDesk& desk = talker.fort;
	if (menu == TalkMenu::Fort) {
		for (const PlacedPlot& p : desk.text->plots)
			out.push_back({Kind::Plot, p.id, plotTitle(tables, talker, p)});
		return out;
	}
	const PlacedPlot* plot = plotOf(talker);
	if (plot == nullptr)
		return out;
	if (menu == TalkMenu::PullDown) {
		out.push_back({Kind::PullDown, plot->id, "Yes, pull it down"});
		return out;
	}
	for (const FortRow* row : buildable(partyTables, tables, party, *desk.text, *desk.works, plot->id, desk.day)) {
		TalkOption tile{
			Kind::Order,
			row->building,
			std::format("{} for {}", buildingName(tables, row->building), row->gold),
			TalkOption::Icon::Coin
		};
		tile.enabled = party.gold >= row->gold;
		if (!tile.enabled)
			tile.redFrom = tile.title.rfind(' ') + 1;
		out.push_back(std::move(tile));
	}
	if (canPullDown(talker, *plot))
		out.push_back({Kind::AskPullDown, plot->id, "Pull it down"});
	return out;
}

std::string fortText(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	TalkMenu menu
) {
	if (!runsFort(talker))
		return {};
	const FortDesk& desk = talker.fort;
	if (menu == TalkMenu::Fort)
		return std::format(
			"Prosperity {}. The taxes bring {} gold each First Day; {} lie in the chest, and it holds {} weeks' worth.",
			prosperity(*desk.works, desk.day),
			weeklyTaxes(partyTables, *desk.works, desk.day),
			party.fort.chest,
			TAX_WEEKS
		);
	const PlacedPlot* plot = plotOf(talker);
	if (plot == nullptr)
		return {};
	std::string text = plotTitle(tables, talker, *plot) + ".";
	if (menu == TalkMenu::PullDown)
		return text + "\nDown to the stones? Nobody gives the gold back.";
	const std::vector<const FortRow*> rows =
		buildable(partyTables, tables, party, *desk.text, *desk.works, plot->id, desk.day);
	for (const FortRow* row : rows)
		text += std::format(
			"\n{}, {} days: {}",
			buildingName(tables, row->building),
			fortDays(tables, *desk.works, row->building, desk.day),
			givesText(*row, party)
		);
	if (const FortRow* row = partyTables.fortRow(workOn(talker, plot->id).building); row != nullptr && rows.empty()) {
		std::string gives = givesText(*row, party);
		gives.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(gives.front())));
		text += "\n" + gives;
	}
	return text;
}

TalkAct fortAct(
	const TalkOption& option,
	const Talker& talker,
	Party& party,
	const Tables& tables,
	const PartyTables& partyTables
) {
	if (!runsFort(talker))
		return {};
	const FortDesk& desk = talker.fort;
	switch (option.kind) {
	case Kind::Fort:
		return toMenu(TalkMenu::Fort);
	case Kind::Plot:
		return toMenu(TalkMenu::Plot, option.id);
	case Kind::AskPullDown:
		return toMenu(TalkMenu::PullDown, option.id);
	case Kind::PullDown: {
		gatherTaxes(partyTables, party, *desk.works, desk.day);
		if (!pullDown(*desk.text, *desk.works, option.id, desk.day))
			return {};
		TalkAct act = toMenu(TalkMenu::Fort, {}, displayName(option.id) + " is free again");
		act.built = option.id;
		return act;
	}
	case Kind::Order:
		return order(option, talker, party, tables, partyTables);
	case Kind::Taxes: {
		const int gold = takeTaxes(party);
		return {TalkAct::Then::Stay, {}, std::format("{} gold of taxes", gold)};
	}
	case Kind::Storage:
		return {TalkAct::Then::Storage, {}, {}};
	case Kind::Rest:
		rested(party);
		return {TalkAct::Then::Stay, {}, "The party wakes rested, under its own roof", bedMinutes(talker.now)};
	default:
		return {};
	}
}
