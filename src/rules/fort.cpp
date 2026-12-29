#include "fort.h"

#include "party_tables.h"
#include "quest_row.h"
#include "quests.h"
#include "shops.h"
#include "../core/paths.h"
#include "../world/calendar.h"
#include "../world/game_time.h"
#include "../world/map_stages.h"
#include "../world/people_row.h"
#include "../world/plot_row.h"
#include "../world/tables.h"
#include "../world/tsv.h"
#include <algorithm>
#include <cctype>
#include <format>
#include <ranges>

namespace {

constexpr int PERCENT = 100;

// "the tavern": a building's name within a sentence.
std::string within(const Tables& tables, std::string_view building) {
	const BuildingRow* row = tables.building(building);
	std::string name = row != nullptr ? row->name : std::string(building);
	name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
	return name;
}

std::string beginning(std::string text) {
	text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
	return text;
}

// The first day of week `week` (restockWeek): its First Day.
int firstDayOf(int week) { return week * WEEKDAYS - START_WEEKDAY + 1; }
int weekOf(int day) { return (day - 1 + START_WEEKDAY) / WEEKDAYS; }

// Who comes by themselves to keep it, by the party's path; empty: nobody.
std::string comes(const FortRow& row, const Party& party) {
	if (row.keepers.empty())
		return {};
	return row.keepers.size() > 1 && party.path == Path::Dark ? row.keepers[1] : row.keepers[0];
}

const PlotWorks& fortWorks(const MapStates& maps) {
	static const PlotWorks NONE;
	const auto it = maps.find(FORT_MAP);
	return it == maps.end() ? NONE : it->second.plots;
}

} // namespace

std::vector<FortRow> parseFort(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] =
		{{"building", true}, {"gold", true}, {"tax"}, {"path"}, {"quest"}, {"keeper"}, {"gives", true}, {"wants"}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<FortRow> rows;
	for (const TsvRow& line : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(line);
		FortRow f;
		f.line = line.line;
		f.building = r.id("building");
		f.gold = r.integer("gold", 1, 1'000'000, 1);
		f.tax = r.integer("tax", 0, PERCENT, 1);
		f.path = r.has("path");
		if (f.path && r.cell("path") != "chosen")
			r.error("path", "'chosen' or nothing");
		f.quest = r.id("quest");
		f.keepers = r.ids("keeper");
		f.gives = r.text("gives");
		f.wants = r.text("wants");
		if (f.wants.empty() != f.quest.empty())
			r.error("wants", "who the quest looks for: with `quest`, and only then");
		if (f.keepers.size() > 2 || (f.keepers.size() == 2 && !f.path))
			r.error("keeper", "one person; or two, the Christian path's and the Pagan's, with `path`");
		if (r.rowOk() && std::ranges::contains(rows, f.building, &FortRow::building))
			r.error("building", "'" + f.building + "' again");
		if (r.rowOk())
			rows.push_back(std::move(f));
	}
	return rows;
}

void checkFort(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& tablesDir,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	MapErrors e(tablesDir + "/fort.tsv");
	for (const FortRow& f : partyTables.fort) {
		if (tables.plotBuilding(f.building) == nullptr)
			e.add(f.line, "building: '" + f.building + "' is not in plot_buildings.tsv");
		if (const QuestRow* q = partyTables.quest(f.quest);
			!f.quest.empty() &&
			(q == nullptr || q->goal.kind != QuestGoal::Kind::Keeper || q->goal.building != f.building))
			e.add(
				f.line,
				"quest: '" + f.quest + "' is no quest of quests.tsv with the goal 'keeper " + f.building + "'"
			);
		for (const std::string& npc : f.keepers)
			if (tables.npc(npc) == nullptr)
				e.add(f.line, "keeper: no person '" + npc + "' in npcs.tsv");
	}
	errors.insert(errors.end(), e.all().begin(), e.all().end());
	for (const QuestRow& q : partyTables.quests)
		if (q.goal.kind == QuestGoal::Kind::Keeper && partyTables.fortRow(q.goal.building) == nullptr)
			errors.push_back(
				std::format("{}/quests.tsv:{}: goal: '{}' is not in fort.tsv", tablesDir, q.line, q.goal.building)
			);
	for (const auto& [id, t] : talk)
		for (const Topic& topic : t.topics) {
			const auto fail = [&](const std::string& what) {
				errors.push_back(std::format("{}:{}: {}", Paths::find(talkDir, id + ".txt"), topic.line, what));
			};
			if (!topic.keeps.empty() && partyTables.fortRow(topic.keeps) == nullptr)
				fail("keeps: no building '" + topic.keeps + "' in fort.tsv");
			if (!topic.keeps.empty() && tables.npc(topic.keeper) == nullptr)
				fail("keeps: no person '" + topic.keeper + "' in npcs.tsv");
			if (!topic.takes.empty() && tables.item(topic.takes) == nullptr)
				fail("takes: no item '" + topic.takes + "' in items/");
			if (!topic.keeps.empty() && std::ranges::count(tables.npcs, id, &NpcRow::talk) != 1)
				fail("keeps: a talk file of one person only");
		}
}

bool standsOn(const PlotWorks& works, std::string_view building, int day) {
	return std::ranges::any_of(works | std::views::values, [&](const PlotWork& w) {
		return w.building == building && plotState(w, day) == PlotState::Built;
	});
}

int prosperity(const PlotWorks& works, int day) {
	return static_cast<int>(std::ranges::count_if(works | std::views::values, [day](const PlotWork& w) {
		return plotState(w, day) == PlotState::Built;
	}));
}

int weeklyTaxes(const PartyTables& tables, const PlotWorks& works, int day) {
	int gold = 0;
	for (const PlotWork& w : works | std::views::values)
		if (const FortRow* row = tables.fortRow(w.building); row != nullptr && plotState(w, day) == PlotState::Built)
			gold += row->gold * row->tax / PERCENT;
	return gold;
}

void gatherTaxes(const PartyTables& tables, Party& party, const PlotWorks& works, int day) {
	FortBook& fort = party.fort;
	const int now = weekOf(day);
	int come = 0;
	for (int week = fort.week + 1; week <= now; week++)
		come += weeklyTaxes(tables, works, firstDayOf(week));
	fort.week = std::max(fort.week, now);
	const int full = TAX_WEEKS * weeklyTaxes(tables, works, day);
	fort.chest = std::max(fort.chest, std::min(fort.chest + come, full)); // what is in it stays, a building gone or not
}

int takeTaxes(Party& party) {
	const int gold = party.fort.chest;
	party.fort.chest = 0;
	party.gold += gold;
	return gold;
}

bool hasEngineers(const Party& party) { return party.fort.keepers.contains(FORT_WORKSHOP); }

int fortDays(const Tables& tables, const PlotWorks& works, std::string_view building, int day) {
	const PlotBuildingRow* row = tables.plotBuilding(building);
	if (row == nullptr)
		return 0;
	constexpr int FOURTHS = 4;
	return standsOn(works, FORT_WORKSHOP, day) ? (row->days * WORKSHOP_FOURTHS + FOURTHS - 1) / FOURTHS : row->days;
}

std::vector<const FortRow*> buildable(
	const PartyTables& partyTables,
	const Tables& tables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	const std::string& plot,
	int day
) {
	std::vector<const FortRow*> out;
	if (!hasEngineers(party))
		return out;
	for (const FortRow& row : partyTables.fort)
		if ((!row.path || party.path != Path::None) &&
			canOrder(text, tables, works, plot, row.building, day) == PlotCheck::Ok)
			out.push_back(&row);
	return out;
}

FortOrder orderFort(
	const PartyTables& partyTables,
	const Tables& tables,
	Party& party,
	const RegionText& text,
	PlotWorks& works,
	const std::string& plot,
	const std::string& building,
	int day
) {
	const FortRow* row = partyTables.fortRow(building);
	if (row == nullptr || !std::ranges::contains(buildable(partyTables, tables, party, text, works, plot, day), row))
		return {};
	if (party.gold < row->gold)
		return {false, std::format("Not enough gold: {} costs {}", within(tables, building), row->gold), {}};
	const int days = fortDays(tables, works, building, day);
	if (orderBuilding(text, tables, works, plot, building, {}, day) != PlotCheck::Ok)
		return {};
	works[plot].readyDay = day + days;
	party.gold -= row->gold;
	FortOrder out{true, std::format("The engineers begin: {} stands in {} days", within(tables, building), days), {}};
	if (const QuestRow* quest = partyTables.quest(row->quest); quest != nullptr && !party.quests[quest->id].given) {
		party.quests[quest->id].given = true;
		out.said = quest->offer;
	}
	return out;
}

bool canKeep(const Party& party, const Topic& topic) {
	return !party.fort.keepers.contains(topic.keeps) && (topic.takes.empty() || countInGrids(party, topic.takes) > 0);
}

void winKeeper(const PartyTables& tables, Party& party, const Topic& topic, std::string_view npc) {
	party.fort.keepers[topic.keeps] = {topic.keeper, std::string(npc)};
	for (const QuestRow& q : tables.quests)
		if (q.goal.kind == QuestGoal::Kind::Keeper && q.goal.building == topic.keeps && q.goal.map.empty())
			party.quests[q.id].met = true;
}

std::vector<std::string>
settleFort(const Tables& tables, const PartyTables& partyTables, Party& party, const MapStates& maps, int day) {
	const PlotWorks& works = fortWorks(maps);
	gatherTaxes(partyTables, party, works, day);
	for (const FortRow& row : partyTables.fort) {
		const std::string who = comes(row, party);
		if (who.empty())
			continue;
		if (standsOn(works, row.building, day))
			party.fort.keepers.try_emplace(row.building, who, who);
		else // the steward goes back to his tent
			party.fort.keepers.erase(row.building);
	}
	std::vector<std::string> said;
	for (const QuestRow& q : partyTables.quests) {
		if (q.goal.kind != QuestGoal::Kind::Keeper || q.goal.map.empty() ||
			!party.fort.keepers.contains(q.goal.building) || !standsOn(works, q.goal.building, day))
			continue;
		QuestProgress& progress = party.quests[q.id];
		if (progress.met || progress.done)
			continue;
		progress.met = true;
		if (const NpcRow* giver = tables.npc(questHolder(party, q)); progress.given && giver != nullptr)
			said.push_back(
				std::format(
					"{} stands and has its keeper: back to {}",
					beginning(within(tables, q.goal.building)),
					giver->name
				)
			);
	}
	return said;
}
