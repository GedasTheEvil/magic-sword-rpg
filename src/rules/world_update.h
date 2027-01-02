#ifndef WORLD_UPDATE_H
#define WORLD_UPDATE_H

// The world's per-frame rules on the GameState (plan exploration-split: out of Exploration::updateWorld), each a small
// system with no GL; what they have for the message line they return. A new per-frame rule gets its own function
// here and one call in updateWorld.

#include "game_state.h"
#include "party_names.h"
#include "quests.h"
#include "../world/movement.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include "../world/monster_row.h"
#include <functional>
#include <string>
#include <vector>

// The whole party down (plan monster-combat): the view fades out this long, then it wakes at the first village.
inline constexpr float DOWN_FADE_SECONDS = 2.f;

// What the fall did this frame.
struct DownStep {
	bool fell = false; // the whole party went down: the fade starts
	bool woke = false; // the fade ended: the party woke (wakeParty), `waking` set; the trip to the village is next
};
// `down`: the fight says the whole party is down. The fade's seconds counted in `downFor`.
DownStep updateDown(GameState& g, bool down, float seconds);

// plan fall-damage: the percent of its maximum health a fall of `metres` takes from each: none under
// BodyTuning::FALL_DAMAGE_FROM, else 10 for each full metre above 5, at most 100.
[[nodiscard]] int fallPercent(float metres);
// That percent of `healthMax`, rounded up.
[[nodiscard]] int fallDamage(float metres, int healthMax);
// A landing from `metres`: every one not dead or stoned is hurt (half into water), no armour or resistance, down to
// unconscious at worst. Feather Fall: nothing. What to say; empty when nothing happened.
std::string hurtByFall(Party& party, float metres, bool water);

// plan village-quests: the kill goals met on the map now (`cleared`: as markKills); a given quest's message.
std::vector<std::string>
questGoalsMet(const Tables& tables, const PartyTables& partyTables, GameState& g, const Cleared& cleared);

// The month's bounties (plan monthly-bounties, bounties.h), each frame: the one of the map the party is on is killed
// once its monster is dead, whoever struck last; those whose time is up move on, but one the party fights or has within
// BOUNTY_SEEN stays until it is away. Each one's message.
std::vector<std::string> followBounties(const Tables& tables, GameState& g);
// The bounty whose monster, or its corpse, belongs on the party's map and is not there yet (Fight::addBounty); null:
// none.
[[nodiscard]] const Bounty* bountyToPlace(const GameState& g);
// Before the fight enters the map: what is left of an earlier month's bounty there is forgotten.
void clearOldBounties(const Party& party, const std::string& region, MapState& state);

// plan magic-normal-spells: the buffs ended by the clock, and the weapons' coats (plan weapon-oils); each one's
// message.
std::vector<std::string> endBuffs(const Tables& tables, GameState& g);

// plan reputation: an animal the party killed in a sacred forest of the region (FightState::takePrey) costs it its name
// with the Balts; each one's message.
std::vector<std::string> sacredHunt(const Tables& tables, GameState& g, const RegionText& region);

// plan party-conditions: what poison and disease took since the last call, by the clock (rest and journeys too).
void drainParty(const PartyTables& partyTables, GameState& g);
// The time a service at a talk takes (TalkAct::minutes): on the clock, its drains taken, and then, for a training, the
// party rested (plan travel-training-heal: after the drains, so they do not undo the heal).
void passServiceTime(const PartyTables& partyTables, GameState& g, double minutes, bool rests);

// plan character-stats-page: each one's maxima follow the worn gear and the buffs at once; the hired help's
// (plan hirelings) first.
void followMaxima(const Tables& tables, const PartyTables& partyTables, GameState& g);

// Water Walk (plan water-walk), each frame on a region, after endBuffs. `obstacles`: what blocks the party there.
constexpr double WATER_WARNING = 10.0; // game minutes before its end the message line warns, over deep water
constexpr int WASHED_PERCENT = 10; // of the maximum health lost, never the last point
struct WaterStep {
	bool washed = false; // it ended over deep water: the party is back on the shore, the view fades in again
	std::string text; // the message line's
};
// On the ground (wading, without the spell): the place is kept (GameState::shore). In the water with the spell: lifted
// onto the surface. The spell over: washed back to the shore kept (else the nearest) from deep water, or from the foot
// of a bank too steep to climb.
WaterStep updateWater(GameState& g, const Region& region, const std::vector<Obstacle>& obstacles);

#endif
