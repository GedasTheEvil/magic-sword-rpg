#include "camp.h"
#include "hirelings.h"
#include "party_tables.h"
#include "quest_row.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cctype>
#include <format>

namespace {

constexpr float STEP_FROM = 1.5f; // metres off the plot the party still stands on it: its ruin may be in the way
constexpr float GIVER_BEFORE = 1.f; // metres before the plot's front, out of the way of what is built there

// "the folded tent": an item's name within a sentence.
std::string within(const ItemRow& item) {
	std::string name = item.name;
	name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
	return "the " + name;
}

} // namespace

std::string escortMissing(const RegionEdge& edge, const Tables& tables, const Party& party) {
	const auto freed = party.quests.find(edge.until);
	if (edge.with.empty() || (freed != party.quests.end() && freed->second.done))
		return {};
	const NpcRow* who = tables.npc(edge.with);
	const std::string name = who != nullptr ? who->name : edge.with;
	if (!follows(party, edge.with))
		return name + " has to come along on this road";
	const ItemRow* item = tables.item(edge.carrying);
	if (item == nullptr || countInGrids(party, item->id) > 0)
		return {};
	return std::format("{}: \"Not without {}. I need one to sleep.\"", name, within(*item));
}

const QuestRow* followerQuest(const PartyTables& tables, const Party& party, std::string_view map) {
	for (const std::string& npc : party.followers)
		for (const QuestRow* q : questsOf(tables, party, npc)) {
			const QuestStep step = questStep(party, *q);
			if (q->goal.map == map && (step == QuestStep::Offer || step == QuestStep::Ready))
				return q;
		}
	return nullptr;
}

const QuestRow* campToRaise(
	const PartyTables& tables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	std::string_view map,
	float x,
	float z
) {
	for (const QuestRow& q : tables.quests) {
		if (q.goal.kind != QuestGoal::Kind::Raise || q.goal.map != map || questStep(party, q) != QuestStep::Waiting ||
			countInGrids(party, q.goal.items.front().first) == 0)
			continue;
		const PlacedPlot* plot = plotAt(text, x, z, STEP_FROM);
		if (plot == nullptr || plot->id != q.goal.plot)
			continue;
		const auto work = works.find(plot->id);
		if (work == works.end() || work->second.building.empty())
			return &q;
	}
	return nullptr;
}

std::string campHint(const Tables& tables, const QuestRow& quest) {
	const ItemRow* item = tables.item(quest.goal.items.front().first);
	return item == nullptr ? std::string{} : "A level place: Space to put up " + within(*item);
}

QuestTalk raiseCamp(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const RegionText& text,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells
) {
	party.quests[quest.id].met = true;
	QuestTalk said = talkQuest(tables, partyTables, party, selected, quest, cells);
	const auto plot = std::ranges::find(text.plots, quest.goal.plot, &PlacedPlot::id);
	if (plot != text.plots.end() && !quest.giver.empty()) {
		const PlanPoint at = plotFront(*plot, PLOT_METRES / 2.f + GIVER_BEFORE);
		stay(party, quest.giver, quest.goal.map, at.x, at.z);
	}
	return said;
}

bool byCamp(const RegionText& text, const PlotWorks& works, const StageTime& time, float x, float z) {
	const PlacedPlot* plot = plotAt(text, x, z, STEP_FROM);
	return plot != nullptr && campStands(*plot, works, time);
}
