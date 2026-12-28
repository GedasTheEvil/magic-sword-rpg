#include "camp.h"
#include "hirelings.h"
#include "party_tables.h"
#include "quest_row.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>

namespace {

constexpr float STEP_FROM = 1.5f; // metres off the plot the party still stands on it: its ruin may be in the way
constexpr float FIRE_REACH = 2.5f; // metres from the old fire pit, where the tent is put up from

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
		const auto plot = std::ranges::find(text.plots, q.goal.plot, &PlacedPlot::id);
		if (plot == text.plots.end())
			continue;
		const PlanPoint fire = campFire(*plot);
		if (std::hypot(x - fire.x, z - fire.z) > FIRE_REACH)
			continue;
		const auto work = works.find(plot->id);
		if (work == works.end() || work->second.building.empty())
			return &q;
	}
	return nullptr;
}

QuestTalk raiseCamp(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells
) {
	party.quests[quest.id].met = true;
	QuestTalk said = talkQuest(tables, partyTables, party, selected, quest, cells);
	leave(party, quest.giver);
	return said;
}

bool byCamp(const RegionText& text, const PlotWorks& works, const StageTime& time, float x, float z) {
	const PlacedPlot* plot = plotAt(text, x, z, STEP_FROM);
	return plot != nullptr && campStands(*plot, works, time);
}
