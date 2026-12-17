#ifndef FORAGE_H
#define FORAGE_H

#include "character.h"
#include "inventory.h"
#include "../world/region.h"
#include "../world/tables.h"
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

// Foraging (plan foraging, design.md Alchemy): reagents grow in a region where its `forage` lines put them, each spot
// drawn as its reagent's plant (a decor row), picked once with the use key or a click within reach: the item goes to
// the selected character's grid, else the next one's with room. A picked spot stays picked for the session, per map
// (regrowth waits for time: design.md, open question 2). GL-free; tests/unit/forage_test.cpp.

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
};

// The spots of a region's forage lines, in the lines' order: each line's forageSpread (region.h). A line whose item is
// not a reagent with a plant (loadRegion reports it) gives none.
[[nodiscard]] std::vector<ForageSpot> forageSpots(const RegionText& text, const Tables& tables);

// Foraging is a knowledge, not a skill (plan foraging-knowledge, design.md Alchemy): the party picks while a
// conscious member knows it (knows, knowledge.h); a herbalist knows it from birth, Žieda teaches it.
constexpr const char* FORAGING = "foraging";
[[nodiscard]] bool canForage(const Party& party);
// The message line when a plant comes in reach: "Chanterelle: Space to pick", or "Chanterelle: nobody in the party
// knows how to pick it" without the knowledge.
[[nodiscard]] std::string plantHint(const Party& party, const DecorRow& plant);

// The message line after a pick by `member` (putInGrids, character.h; -1: nobody had room, or nobody knows
// foraging): "Egle picks Chanterelle", "No room for the Chanterelle", "Nobody in the party knows how to forage the
// Chanterelle".
[[nodiscard]] std::string pickText(const Party& party, const ItemRow& item, int member);

// The spots of the map the party is on and the ones picked on every map it has been to this session.
class ForageState {
  public:
	// The party is on map `map` (its folder) with these spots: the ones picked there before stay picked.
	void enter(const std::string& map, std::vector<ForageSpot> spots);
	[[nodiscard]] const std::vector<ForageSpot>& spots() const { return spots_; }
	[[nodiscard]] bool picked(size_t i) const;
	// The spots not picked yet.
	[[nodiscard]] int left() const;
	// The spot to pick: the nearest unpicked one within REACH and HALF_DEG of the look, or within UNDERFOOT; -1 none.
	[[nodiscard]] int inReach(float x, float z, float yawDeg) const;
	// Whether spot i is close enough to pick from (x, z), whichever way the party looks (a click on it).
	[[nodiscard]] bool reaches(size_t i, float x, float z) const;
	// Picks spot i into the party (putInGrids): who got it; -1, and the spot stays, when nobody knows foraging
	// (canForage), nobody had room or it is picked.
	int pick(size_t i, const Tables& tables, Party& party, int selected, ItemCells cells);

  private:
	std::string map_;
	std::vector<ForageSpot> spots_;
	std::map<std::string, std::set<size_t>> picked_; // by map: the spots' numbers
};

#endif
