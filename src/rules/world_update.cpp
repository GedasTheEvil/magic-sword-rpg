#include "world_update.h"
#include "afflictions.h"
#include "weapon_oils.h"
#include "character_stats.h"
#include "combat.h"
#include "hirelings.h"
#include "quests.h"
#include "reputation.h"
#include "../world/body.h"
#include "../world/links.h"
#include <algorithm>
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

namespace {
constexpr float METRE_SLACK = 0.001f; // a 6 m edge measured as 5.9999 is 6
}

int fallPercent(float metres) {
	if (metres < BodyTuning::FALL_DAMAGE_FROM - METRE_SLACK)
		return 0;
	return std::min(100, 10 * (static_cast<int>(metres + METRE_SLACK) - 5));
}

int fallDamage(float metres, int healthMax) { return (healthMax * fallPercent(metres) + 99) / 100; }

std::string hurtByFall(Party& party, float metres, bool water) {
	const int percent = fallPercent(metres) / (water ? 2 : 1);
	if (percent == 0 || partyBuff(party, SpellEffect::FeatherFall) != nullptr)
		return {};
	for (Character& c : party.members) {
		if (c.conditions.test(static_cast<size_t>(Condition::Dead)) ||
			c.conditions.test(static_cast<size_t>(Condition::Stoned)))
			continue;
		const int damage = fallDamage(metres, c.healthMax) / (water ? 2 : 1);
		// Down to unconscious, never dead: dead is at minus endurance.
		loseHealth(c, std::min(damage, c.health - (1 - c.attribute(Attribute::Endurance))));
	}
	return std::format(
		"The party fell {} m{}: {} % of their health",
		static_cast<int>(metres + METRE_SLACK),
		water ? " into water" : "",
		percent
	);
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
	std::string tired = tireHasted(g.party, g.time.minutes); // plan magic-expert-effects
	for (const std::string& id : expireBuffs(g.party, g.time.minutes))
		if (const std::string name = buffName(tables, Buff{.spell = id}); !name.empty())
			said.push_back(name + " ends");
	if (!tired.empty())
		said.push_back(std::move(tired));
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
	if (g.drainedTo >= 0.0) {
		drainConditions(partyTables, g.party, g.drainedTo, g.time.minutes);
		regenerate(g.party, g.drainedTo, g.time.minutes); // plan magic-expert-effects
	}
	g.drainedTo = g.time.minutes;
}

void followMaxima(const Tables& tables, const PartyTables& partyTables, GameState& g) {
	applyHelp(partyTables, g.party); // plan hirelings
	for (Character& c : g.party.members)
		updateMaxima(tables, partyTables, c);
}
