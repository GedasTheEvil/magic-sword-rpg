#include "world_update.h"
#include "afflictions.h"
#include "weapon_oils.h"
#include "character_stats.h"
#include "combat.h"
#include "hirelings.h"
#include "quests.h"
#include "reputation.h"
#include "../world/links.h"
#include <format>

DownStep updateDown(GameState& g, bool down, float seconds) {
	DownStep step;
	if (down && g.downFor < 0.f) {
		g.downFor = 0.f;
		step.fell = true;
	}
	if (g.downFor >= 0.f) {
		g.downFor += seconds;
		if (g.downFor >= DOWN_FADE_SECONDS) {
			wakeParty(g.party);
			g.downFor = -1.f;
			g.waking = true;
			step.woke = true;
		}
	}
	return step;
}

std::vector<std::string> questGoalsMet(
	const Tables& tables,
	const PartyTables& partyTables,
	GameState& g,
	const std::function<bool(const std::vector<std::string>&)>& cleared
) {
	std::vector<std::string> said;
	for (const QuestRow* q : markKills(partyTables, g.party, mapName(g.mapDir), cleared))
		if (questStep(g.party, *q) == QuestStep::Ready)
			if (const NpcRow* giver = tables.npc(questHolder(g.party, *q)))
				said.push_back(std::format("Quest goal met: back to {}", giver->name));
	return said;
}

std::vector<std::string> endBuffs(const Tables& tables, GameState& g) {
	std::vector<std::string> said;
	for (const std::string& id : expireBuffs(g.party, g.time.minutes))
		if (const std::string name = buffName(tables, Buff{.spell = id}); !name.empty())
			said.push_back(name + " ends");
	for (std::string& line : expireCoats(tables, g.party, g.time.minutes)) // plan weapon-oils
		said.push_back(std::move(line));
	return said;
}

std::vector<std::string> sacredHunt(const Tables& tables, GameState& g, const RegionText& region) {
	std::vector<std::string> said;
	for (const FightState::Prey& p : g.fight.takePrey())
		if (sacredForestAt(region, p.x, p.z) != nullptr)
			if (std::string text = changeReputation(tables, g.party, BALTIC, REPUTATION_SACRED); !text.empty())
				said.push_back("A kill in a sacred forest. " + text);
	return said;
}

void drainParty(const PartyTables& partyTables, GameState& g) {
	if (g.drainedTo >= 0.0)
		drainConditions(partyTables, g.party, g.drainedTo, g.time.minutes);
	g.drainedTo = g.time.minutes;
}

void followMaxima(const Tables& tables, const PartyTables& partyTables, GameState& g) {
	applyHelp(partyTables, g.party); // plan hirelings
	for (Character& c : g.party.members)
		updateMaxima(tables, partyTables, c);
}
