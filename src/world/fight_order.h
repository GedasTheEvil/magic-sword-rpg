#ifndef FIGHT_ORDER_H
#define FIGHT_ORDER_H

#include "indoor.h"
#include "tables_fwd.h"
#include "walk_grid.h"
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The fights of an indoor map in the order a party on foot comes to them (plan fight-sim: bin/fightsim), read from the
// map alone. GL-free; tests/unit/fight_order_test.cpp.

namespace FightOrderTuning {
constexpr float NEAR = 8.f; // metres on foot between the places of two `monster` lines that are one fight
constexpr float ONE_FLOOR = 1.f; // metres between a place's floor and the walk grid's: past it another floor
} // namespace FightOrderTuning

// One fight: `monster` lines in one sector or near each other.
struct FightGroup {
	// What the ids of its lines have in common ("old_face" of old_face_rats and old_face_bats), else the id of the
	// first; without ids the first one's sector.
	std::string name;
	std::vector<std::string> lines; // their keys (lineKey), the nearest first
	std::vector<PlacedMonster> placed; // the lines
	int count = 0; // monsters
	float walk = 0.f; // metres on foot to the nearest line; on past the last one's when there is no way
	bool reached = false; // whether there is a way on the walk grid (none: over a lift, on an upper floor)

	[[nodiscard]] bool has(std::string_view monsterKey) const; // a Monster::key of one of its lines
};

// Every door (a mover of the ceiling) of the map open; the lifts stay where they start.
void openDoors(IndoorMap& map);

// The groups by the way from `from`, the ones without a way last. The peaceful and the timid are no fight.
[[nodiscard]] std::vector<FightGroup>
fightOrder(const IndoorMap& map, const Tables& tables, const WalkGrid& grid, PlanPoint from);

// The fights as the command line names them, in that order: each a group's name, or the beginning of its lines' ids;
// two joined by `+` are one fight. None, `why` set: a name that is no line's.
[[nodiscard]] std::optional<std::vector<FightGroup>>
namedFights(const std::vector<FightGroup>& all, const std::vector<std::string>& names, std::string& why);

#endif
