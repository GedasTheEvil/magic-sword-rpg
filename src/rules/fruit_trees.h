#ifndef FRUIT_TREES_H
#define FRUIT_TREES_H

#include "character.h"
#include "fight_state.h"
#include "inventory.h"
#include "../world/map_state.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include <cstddef>
#include <map>
#include <string>
#include <vector>

// Fruit trees (plan map-items, design.md Items): a region's `fruit_tree` lines. At the end of summer and in autumn the
// party picks an apple a day of each, FRUIT_A_YEAR a calendar year, with the use key or a click within reach; anyone
// can. The tree stands all year (its decor), its fruit is a model of its own, drawn while some are left. What was
// picked is kept in the map's state (MapState::fruit). GL-free; tests/unit/fruit_trees_test.cpp.

constexpr int FRUIT_A_YEAR = 6;
constexpr int FRUIT_FROM_MONTH = 8, FRUIT_FROM_DAY = 15; // the season's first day...
constexpr int FRUIT_TO_MONTH = 11, FRUIT_TO_DAY = 30; // ...and its last

enum class FruitStand : std::uint8_t {
	None, // out of the season
	Ripe,
	Tomorrow, // picked today already
	Empty // the year's are picked
};
// What a tree has on the clock's day, by what was picked of it.
[[nodiscard]] FruitStand fruitStand(const FruitPicked& picked, int gameDay);
// It after another one picked on that day.
[[nodiscard]] FruitPicked pickedOnce(const FruitPicked& picked, int gameDay);

struct FruitTree {
	const ItemRow* item = nullptr;
	const DecorRow* tree = nullptr;
	const DecorRow* fruit = nullptr; // drawn with it while some are left
	float x = 0.f, z = 0.f, yawDeg = 0.f;
	float y = 0.f; // the ground under it: 0 from fruitTrees, the game sets it
	float trunk = 0.f; // its trunk's radius (trunkRadius)
	std::string key;
};
// The region's, in its lines' order; a line with an unknown id (loadRegion reports it) gives none.
[[nodiscard]] std::vector<FruitTree> fruitTrees(const RegionText& text, const Tables& tables);

// The message line as the tree comes in reach, or is used with nothing to pick: "Apple tree: Space to pick an apple",
// "Apple tree: come back tomorrow", "Apple tree: no apples left this year"; empty out of the season.
[[nodiscard]] std::string fruitHint(const FruitTree& tree, FruitStand stand);

// The trees of the map the party is on, and what it picked of them.
class FruitTreeState {
  public:
	void enter(const MapState& state, std::vector<FruitTree> trees);
	void store(MapState& state) const { state.fruit = picked_; }
	[[nodiscard]] const std::vector<FruitTree>& trees() const { return trees_; }
	[[nodiscard]] FruitStand stand(size_t i, int gameDay) const;
	// Whether its fruit is drawn: some are left, today's picked or not.
	[[nodiscard]] bool shows(size_t i, int gameDay) const;
	// The nearest in front of the party within reach, in the season; -1: none.
	[[nodiscard]] int inReach(float x, float z, float yawDeg, int gameDay) const;
	// Whether the trunk's edge is within FORAGE_REACH, whichever way the party looks (a click).
	[[nodiscard]] bool reaches(size_t i, float x, float z) const;
	// The tree along a ray, its trunk or its crown, in the season; -1: none.
	[[nodiscard]] int under(const ViewRay& ray, int gameDay) const;
	// Picks one into the party (putInGrids): the message line. No room, or none to pick: nothing is counted.
	std::string pick(size_t i, const Tables& tables, Party& party, int selected, ItemCells cells, int gameDay);

  private:
	std::vector<FruitTree> trees_;
	std::map<std::string, FruitPicked> picked_; // the map's, by key
};

#endif
