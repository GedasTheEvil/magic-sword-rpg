#include "builders.h"
#include "fight_state.h"
#include "hirelings.h"
#include "party_tables.h"
#include "quest_row.h"
#include "quests.h"
#include "../world/map_stages.h"
#include "../world/people_row.h"
#include "../world/plot_row.h"
#include "../world/tables.h"
#include "../world/walkers.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <format>

namespace {

constexpr float SITE_REACH = 4.f; // metres off the plot the work can be begun from
constexpr float SITE_CLEAR = 0.6f; // metres off it the party has to be: what goes up there would shut it in
constexpr float ELBOW = 2.f; // metres between the party and where a craftsman takes his stand
// Where they stand by the site: metres from the plot's middle, to its side and to its front. Off the way to the door.
constexpr std::array<PlanPoint, 6> STANDS = {
	{{-3.5f, 8.2f}, {3.5f, 8.2f}, {-8.2f, 3.f}, {8.2f, 3.f}, {-8.2f, -3.f}, {8.2f, -3.f}}
};

// The craftsman of the trade who follows the party; null: none does.
const QuestBuilder* among(const Party& party, const std::vector<QuestBuilder>& trade) {
	const auto it = std::ranges::find_if(trade, [&](const QuestBuilder& w) { return follows(party, w.npc); });
	return it == trade.end() ? nullptr : &*it;
}

std::string nameOf(const Tables& tables, const std::string& npc) {
	const NpcRow* row = tables.npc(npc);
	return row != nullptr ? row->name : npc;
}

// "a mason and a carpenter"
std::string listed(const std::vector<std::string>& words) {
	std::string text;
	for (size_t i = 0; i < words.size(); i++)
		text += (i == 0 ? "" : i + 1 == words.size() ? " and " : ", ") + words[i];
	return text;
}

// "the church": a building's name within a sentence.
std::string within(const Tables& tables, const std::string& building) {
	const BuildingRow* row = tables.building(building);
	std::string name = row != nullptr ? row->name : building;
	name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
	return name;
}

// The trades nobody with the party has, by what the first of each is.
std::vector<std::string> missing(const Tables& tables, const Party& party, const QuestRow& quest) {
	std::vector<std::string> out;
	for (const std::vector<QuestBuilder>& trade : quest.goal.by)
		if (among(party, trade) == nullptr)
			if (const NpcRow* row = tables.npc(trade.front().npc))
				out.push_back(row->role);
	return out;
}

bool ordered(const Party& party, const QuestRow& quest) {
	const auto it = party.quests.find(quest.id);
	return it != party.quests.end() && !it->second.pieces.empty();
}

} // namespace

bool mayJoin(const PartyTables& tables, const Party& party, std::string_view npc) {
	if (away(party, npc))
		return false;
	bool craftsman = false;
	for (const QuestRow& q : tables.quests)
		if (q.goal.npc == npc) // plan bandit-lair: along only while somebody waits for them
			return questStep(party, q) == QuestStep::Waiting;
	for (const QuestRow& q : tables.quests)
		for (const std::vector<QuestBuilder>& trade : q.goal.by) {
			if (!std::ranges::contains(trade, npc, &QuestBuilder::npc))
				continue;
			craftsman = true;
			if (questStep(party, q) == QuestStep::Waiting && !ordered(party, q) && among(party, trade) == nullptr)
				return true;
		}
	return !craftsman;
}

const QuestRow* siteHere(
	const Tables& tables,
	const PartyTables& partyTables,
	const Party& party,
	const RegionText& text,
	const PlotWorks& works,
	float x,
	float z,
	int day
) {
	const PlacedPlot* plot = plotAt(text, x, z, SITE_REACH);
	if (plot == nullptr)
		return nullptr;
	const auto it = std::ranges::find_if(partyTables.quests, [&](const QuestRow& q) {
		return !q.goal.by.empty() && q.goal.map == text.header.name.value && q.goal.plot == plot->id &&
			   questStep(party, q) == QuestStep::Waiting && !ordered(party, q) &&
			   canOrder(text, tables, works, plot->id, q.goal.building, day) == PlotCheck::Ok;
	});
	return it == partyTables.quests.end() ? nullptr : &*it;
}

std::string siteHint(const Tables& tables, const Party& party, const QuestRow& quest) {
	const std::string place = "The place for " + within(tables, quest.goal.building) + ": ";
	const std::vector<std::string> wanted = missing(tables, party, quest);
	return place + (wanted.empty() ? "Space to begin the work" : "bring " + listed(wanted));
}

SiteWork startBuilding(
	const Tables& tables,
	Party& party,
	const RegionText& text,
	PlotWorks& works,
	const QuestRow& quest,
	float x,
	float z,
	int day
) {
	const auto plot = std::ranges::find(text.plots, quest.goal.plot, &PlacedPlot::id);
	if (plot == text.plots.end() || !missing(tables, party, quest).empty())
		return {false, siteHint(tables, party, quest)};
	if (plotAt(text, x, z, SITE_CLEAR) == &*plot)
		return {false, "The party stands where " + within(tables, quest.goal.building) + " goes: step aside first"};
	if (orderBuilding(text, tables, works, plot->id, quest.goal.building, {}, day) != PlotCheck::Ok)
		return {};
	std::vector<std::string> names;
	int haste = 1;
	size_t stand = 0;
	for (const std::vector<QuestBuilder>& trade : quest.goal.by) {
		const QuestBuilder& who = *among(party, trade);
		names.push_back(nameOf(tables, who.npc));
		haste = std::max(haste, who.haste);
		party.quests[quest.id].pieces.insert(who.npc);
		PlanPoint at = plotPoint(*plot, STANDS[stand++ % STANDS.size()]);
		while (std::hypot(at.x - x, at.z - z) < ELBOW)
			at = plotPoint(*plot, STANDS[stand++ % STANDS.size()]);
		stay(party, who.npc, quest.goal.map, at.x, at.z);
	}
	const int days = (tables.plotBuilding(quest.goal.building)->days + haste - 1) / haste;
	works[plot->id].readyDay = day + days;
	return {
		true,
		std::format("{} go to work: {} stands in {} days", listed(names), within(tables, quest.goal.building), days)
	};
}

std::vector<std::string>
buildingsDone(const Tables& tables, const PartyTables& partyTables, Party& party, const MapStates& maps, int day) {
	std::vector<std::string> said;
	for (const QuestRow& q : partyTables.quests) {
		if (q.goal.kind != QuestGoal::Kind::Build)
			continue;
		const auto map = maps.find(q.goal.map);
		if (map == maps.end())
			continue;
		const auto work = map->second.plots.find(q.goal.plot);
		if (work == map->second.plots.end() || work->second.building != q.goal.building ||
			plotState(work->second, day) != PlotState::Built)
			continue;
		if (ordered(party, q))
			for (const std::string& npc : party.quests[q.id].pieces) {
				const auto at = party.settled.find(npc);
				const std::string key = std::string(FightState::VILLAGER_KEY) + settledKey(npc);
				if (at != party.settled.end() && at->second.map == q.goal.map && !map->second.kills.contains(key))
					party.settled.erase(at);
			}
		QuestProgress& progress = party.quests[q.id];
		if (progress.met || progress.done)
			continue;
		progress.met = true;
		if (const NpcRow* giver = tables.npc(questHolder(party, q)); progress.given && giver != nullptr) {
			std::string name = within(tables, q.goal.building);
			name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
			said.push_back(std::format("{} stands: back to {}", name, giver->name));
		}
	}
	return said;
}
