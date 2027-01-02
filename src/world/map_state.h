#ifndef MAP_STATE_H
#define MAP_STATE_H

// What the game remembers of each map (plan game-state-complete), GL-free: GameState::maps holds one per map the
// party has been to, by the map's name; a save game will write them. The parts that play on a map read its state on
// entering it and write it back on leaving (FightState, ForageState, MapMovers: store); they keep no memory of other
// maps. Everything in it is named by stable keys (lineKey, map_lines.h; development.md, Saved data), never by index.

#include "explored.h"
#include "indoor.h"
#include "map_stages.h"
#include "movers.h"
#include "region.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

// Where a monster fell and whether its corpse was looted (plan monster-combat: the kills kept, MM6's way).
struct DeadMonster {
	float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	bool looted = false;
	// plan monster-loot: the item on it, rolled at the kill, as parseItem reads it (rules/item.h); empty: none.
	// `emptied`: its gold is taken, the item left for want of room.
	std::string item;
	bool emptied = false;
};

// A living monster's drain (plan alchemy-elements, Monster::startWasting): health a tick, seconds left.
struct Wasting {
	int amount = 0;
	float seconds = 0.f;
};

// What the party knows of a trap or a secret door, by its key (plan traps-secret-doors, src/rules/traps.h).
struct TrapMark {
	bool seen = false; // perceived
	bool spent = false; // sprung, disarmed or opened
	[[nodiscard]] bool operator==(const TrapMark&) const = default;
};

// What is left in an opened chest (plans dungeon-chests, chest-screen; src/rules/chests.h).
struct ChestItem {
	std::string key; // as parseItem reads it
	bool known = false; // identified by the party in the chest
	[[nodiscard]] bool operator==(const ChestItem&) const = default;
};
struct ChestLeft {
	int gold = 0;
	std::vector<ChestItem> items;
	[[nodiscard]] bool empty() const { return gold <= 0 && items.empty(); }
	[[nodiscard]] bool operator==(const ChestLeft&) const = default;
};

// What the party picked of a fruit tree (plan map-items, src/rules/fruit_trees.h).
struct FruitPicked {
	int year = 0, count = 0; // so many in that calendar year
	int day = 0; // the clock's day of the last one
	[[nodiscard]] bool operator==(const FruitPicked&) const = default;
};

struct MapState {
	// The clock's days the party first came here and last arrived (plan region-monster-reset, arrive); 0: not yet, or
	// not since an older save.
	int firstVisit = 0, lastVisit = 0;
	std::map<std::string, DeadMonster> kills; // by Monster::key
	std::map<std::string, Wasting> wasting; // by Monster::key: the ones a drain is on
	bool provoked = false; // its villagers attacked: they are monsters (plan village-walkers)
	std::set<std::string> picked; // its forage spots picked, by ForageSpot::key (plan foraging)
	std::map<std::string, FruitPicked> fruit; // its fruit trees picked from, by their ids; none: full
	std::optional<ExploredGrid> explored; // what the party has seen of it (plans map-screen, cartography)
	std::map<std::string, MoverState> movers; // its doors and lifts where they stand, by moverKey (plan map-movers)
	std::map<std::string, ChestLeft> chests; // its chests opened, by their ids
	std::map<std::string, TrapMark> traps; // its traps and secret doors, by TrapState::Thing::key: none, all unknown
	std::set<std::string> marks; // its spell marks struck, by their ids (plan fire-proving-grounds)
	PlotWorks plots; // what was built on its plots, by their ids (plan map-stages); none: ruins
};

using MapStates = std::map<std::string, MapState>; // by map name

// A region's monsters, animals and plants come back every two years, counted from the party's first visit (plan
// region-monster-reset, design.md Maps).
constexpr int RESET_DAYS = 2 * 365;
// Whether a period of RESET_DAYS from the day `first` has ended since the day `last`.
[[nodiscard]] bool resetDue(int first, int last, int today);
// The kills, corpses and drains of the region's `monster` lines without `once` forgotten, and the picks of its `forage`
// lines and of its `item` lines with `returns` (plan map-items). The villagers' kills, the other lying items taken and
// all else stay.
void resetRegion(MapState& state, const RegionText& text);
// The party arrives on a map by a trip, or starts there (a load is no arrival): the days kept, the region reset when
// due. `region` null: an indoor map, never reset. Before the fight and the forage read the state.
void arrive(MapState& state, const RegionText* region, int today);

// The party arrives on a map: its explored grid made on the first visit, kept after.
void enterExplored(MapState& state, const Region& region);
void enterExplored(MapState& state, const IndoorMap& map);
// The explored grid of `map`; null before its first visit.
[[nodiscard]] const ExploredGrid* exploredGrid(const MapStates& maps, const std::string& map);
// What was built on the plots of `map` (plan exploration-topics); none when the party has not been there.
[[nodiscard]] const PlotWorks& plotWorks(const MapStates& maps, const std::string& map);

#endif
