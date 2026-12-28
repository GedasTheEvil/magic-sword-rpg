#ifndef BOUNTY_PLACE_H
#define BOUNTY_PLACE_H

#include "collision.h"
#include "region.h"
#include "walk_grid.h"
#include "../core/rng.h"
#include <optional>
#include <string>
#include <vector>

// Where a month's bounty can stand on a region (plan monthly-bounties; src/rules/bounties.h), read from the map as it
// is now: dry ground a body walks, reached from the region's start, far from every person's place, door and road's end,
// out of the sacred forests, beside no other monster's place. GL-free; tests/unit/bounties_test.cpp.

namespace BountyPlaceTuning {
constexpr float STEP = 4.f; // metres between two places looked at
constexpr float PEOPLE = 80.f; // metres from a walker's place and way, a door, a road's end, the region's start
constexpr float PARTY = 60.f; // metres from the party
constexpr float EDGE = 24.f; // metres from the region's edge
constexpr float SACRED = 15.f; // metres past a sacred forest's rim
constexpr float MONSTERS = 30.f; // metres past another monster group's rim
constexpr float ROOM = 2.f; // metres round it that are free too
} // namespace BountyPlaceTuning

class BountyGround {
  public:
	// `decor`: what blocks a body on the region.
	BountyGround(const Region& region, const std::vector<Obstacle>& decor);
	[[nodiscard]] const std::vector<PlanPoint>& places() const { return places_; }
	// One of them, away from the party; none: there is none.
	[[nodiscard]] std::optional<PlanPoint> draw(PlanPoint party, Rng& rng) const;

  private:
	std::vector<PlanPoint> places_;
};

// Where the place is for one who stands at `from`: "in the woods, some 250 paces to the north-east".
[[nodiscard]] std::string bountyPlaceText(const Region& region, PlanPoint at, PlanPoint from);

#endif
