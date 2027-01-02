#ifndef FAR_SIGHT_H
#define FAR_SIGHT_H

// Far Sight's dots on the minimap (plan far-sight-dot-colours, design.md Magic), GL-free: what shows at the rank the
// spell was cast at, and in which colour. Normal: the monsters by whether they threaten, the corpses (the walkers are
// the caller's, among the friends); expert: the items on the ground too; master: the armed traps and the chests with
// something in them; grandmaster: the shut secret doors. tests/unit/far_sight_test.cpp.

#include "chests.h"
#include "forage.h"
#include "traps.h"
#include "../world/indoor.h"
#include "../world/monsters.h"
#include "../world/rule_names.h"
#include <cstdint>
#include <vector>

enum class MonsterDot : std::uint8_t { None, Enemy, Friend, Corpse };
// A living one: enemy while it threatens the party, else friend; a corpse till it is `looted`.
[[nodiscard]] MonsterDot monsterDot(const Monster& m, bool looted); // the same at every rank

// The dots by colour, each world (x, z). `traps`: the armed traps and the chests alike.
struct FarSightDots {
	std::vector<PlanPoint> items, corpses, traps, secrets, friends, enemies;
};
void addMonsterDot(FarSightDots& dots, const Monster& m, bool looted);
// The lying items and, while the party `forages`, the plants; the picked ones not.
void addItemDots(FarSightDots& dots, const ForageState& forage, bool forages, Rank rank);
// The chests not empty, the armed floor traps (a chest's trap shows as its chest) and the shut secret doors.
void addChestAndTrapDots(FarSightDots& dots, const ChestState& chests, const TrapState& traps, Rank rank);

#endif
