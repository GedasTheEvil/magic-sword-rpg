#ifndef FIGHTSIM_RAID_H
#define FIGHTSIM_RAID_H

#include "../../src/model/model_info.h"
#include "../../src/rules/character.h"
#include "../../src/world/collision.h"
#include "../../src/world/fight_order.h"
#include "../../src/world/indoor.h"
#include "../../src/world/tables_fwd.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// One try of a party at an indoor map's fights by the game's own rules (FightState), played by a simple bot. Its policy
// and limits: tools/fight_sim.py's help.

namespace BotTuning {
constexpr float HOLD_SECONDS = 1.5f; // it lets them come so long, then goes at them...
constexpr float BLOW_AT = 2.f; // ...up to this near
constexpr float HEAL_BELOW = 0.5f; // of a member's health: the healing spell
constexpr float REST_BEFORE = 0.7f; // of the party's health: under it, or one down, it rests before a fight...
constexpr float REST_WITHIN = 0.5f; // ...and in one once nothing is after it
constexpr float REST_CLEAR = 8.f; // metres to the nearest enemy to walk off to a rest
constexpr int RESIST_TOO_MUCH = 50; // percent: no attack spell at one that resists it so far
constexpr float FIGHT_SECONDS = 400.f; // a fight longer than this is unfinished
constexpr int MAX_RESTS = 8; // more than so many too
} // namespace BotTuning

// What every try shares.
struct RaidMap {
	const Tables& tables;
	const PartyTables& partyTables;
	IndoorMap map; // its doors open
	std::vector<Obstacle> decor;
	Entrance entrance;
	std::map<std::string, ModelInfo> models; // the monsters', by their row's id
	std::vector<FightGroup> fights;
	Party party; // as it sets out, whole
	int minute = 0; // of the day it sets out
	bool magic = true;
	bool rests = true;
	bool alone = false; // the monsters of no fight are dead and looted
};

enum class RaidEnd : std::uint8_t { Won, Lost, Unfinished };

struct FightResult {
	int rests = 0; // before and in it
	float health = 0.f; // of the party's whole at its end, 0 to 1
	int down = 0; // members down at once, the most
	float seconds = 0.f;
};

struct RaidResult {
	RaidEnd end = RaidEnd::Won;
	std::vector<FightResult> fights; // the ones come to; the last is where it was lost
	int dead = 0; // members at the end
};

// The same seed gives the same result. A model that does not load is an error.
[[nodiscard]] RaidResult raid(const RaidMap& where, std::uint64_t seed, std::vector<std::string>& errors);

#endif
