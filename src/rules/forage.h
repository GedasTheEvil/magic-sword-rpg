#ifndef FORAGE_H
#define FORAGE_H

#include "character.h"
#include "inventory.h"
#include "../world/map_state.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include <cstddef>
#include <set>
#include <string>
#include <vector>

// Foraging (plan foraging, design.md Alchemy): reagents grow in a region where its `forage` lines put them, each spot
// drawn as its reagent's plant (a decor row), picked once with the use key or a click within reach: the item goes to
// the selected character's grid, else the next one's with room. A picked spot stays picked, in its map's state
// (MapState::picked), until the region's reset brings the plants back (plan region-monster-reset). GL-free;
// tests/unit/forage_test.cpp.

namespace ForageTuning {
constexpr float REACH = FORAGE_REACH; // metres from the party's middle to a spot's, in front of it...
constexpr float HALF_DEG = 60.f; // ...within this of the way it looks
constexpr float UNDERFOOT = 1.f; // metres: this close, any way it looks
} // namespace ForageTuning

// One spot where a reagent grows.
struct ForageSpot {
	const ItemRow* item = nullptr; // a reagent with a plant
	const DecorRow* plant = nullptr; // what is drawn there
	float x = 0.f, z = 0.f;
	float y = 0.f; // the ground under it: 0 from forageSpots, the game sets it
	float yawDeg = 0.f; // the plant's turn: from its line and number, the same every time
	int line = 0; // its forage line in region.map
	std::string key; // its stable key (groupKey, map_lines.h): its pick is kept by it
	bool lying = false; // an `item` line's (plan promotion-quests): it lies there, anyone picks it up
};

// The spots of a region's forage lines, in the lines' order: each line's forageSpread (region.h). A line whose item is
// not a reagent with a plant (loadRegion reports it) gives none.
[[nodiscard]] std::vector<ForageSpot> forageSpots(const RegionText& text, const Tables& tables);
// The items a map's `item` lines lay down (plan promotion-quests: a quest's broken bell), drawn as their `lies` decor
// row, taken once as a plant is; an item without one (checkLyingItems reports it) gives none.
[[nodiscard]] std::vector<ForageSpot> lyingSpots(const std::vector<LyingItem>& items, const Tables& tables);

// Foraging is a knowledge, not a skill (plan foraging-knowledge, design.md Alchemy): the party picks while a
// conscious member knows it (knows, knowledge.h); a herbalist knows it from birth, Žieda teaches it.
constexpr const char* FORAGING = "foraging";
[[nodiscard]] bool canForage(const Party& party);
// The message line when a plant comes in reach: "Chanterelle: Space to pick", or "Chanterelle: nobody in the party
// knows how to pick it" without the knowledge; a lying item's: "Broken bell: Space to pick up".
[[nodiscard]] std::string plantHint(const Party& party, const ForageSpot& spot);

// The message line after a pick by `member` (putInGrids, character.h; -1: nobody had room, or nobody knows
// foraging): "Egle picks Chanterelle", "No room for the Chanterelle", "Nobody in the party knows how to forage the
// Chanterelle"; a lying item's "Egle picks up the Broken bell".
[[nodiscard]] std::string pickText(const Party& party, const ForageSpot& spot, int member);

// The spots of the map the party is on and the ones picked there.
class ForageState {
  public:
	// The party is on a map with these spots: the ones picked there before (its `state`) stay picked.
	void enter(const MapState& state, std::vector<ForageSpot> spots);
	// The picks written into the map's state (plan game-state-complete): on leaving it, before a save.
	void store(MapState& state) const { state.picked = picked_; }
	[[nodiscard]] const std::vector<ForageSpot>& spots() const { return spots_; }
	[[nodiscard]] bool picked(size_t i) const;
	// The plants not picked yet (lying items not counted).
	[[nodiscard]] int left() const;
	// The spot to pick: the nearest unpicked one within REACH and HALF_DEG of the look, or within UNDERFOOT; -1 none.
	[[nodiscard]] int inReach(float x, float z, float yawDeg) const;
	// Whether spot i is close enough to pick from (x, z), whichever way the party looks (a click on it).
	[[nodiscard]] bool reaches(size_t i, float x, float z) const;
	// Picks spot i into the party (putInGrids): who got it; -1, and the spot stays, when nobody knows foraging
	// (canForage; a lying item needs none), nobody had room or it is picked.
	int pick(size_t i, const Tables& tables, Party& party, int selected, ItemCells cells);

  private:
	std::vector<ForageSpot> spots_;
	std::set<std::string> picked_; // the map's, by key
};

#endif
