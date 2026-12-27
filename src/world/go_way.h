#ifndef GO_WAY_H
#define GO_WAY_H

#include "walk_grid.h"
#include <optional>
#include <utility>
#include <vector>

// The way the party walks by itself in a scenario (`go`, plan scenario-goto; src/game/scenario_go.h drives it),
// GL-free: a way over the walk grid, followed with the party's own movement: each update says which way to look, the
// caller holds the forward key. tests/unit/go_way_test.cpp.

namespace GoTuning {
constexpr float ARRIVED = 0.1f; // metres from its end it is there...
constexpr float NEAR_ENOUGH = 0.3f; // ...or this near where it gets no nearer (a wall beside the point)
constexpr float PASSED = 0.3f; // metres from a point of the way it goes on to the next
constexpr float GAIN = 0.05f; // metres nearer to the next point that count as coming on
constexpr int STUCK_TICKS = 30; // updates without coming on: something stands in the way
} // namespace GoTuning

class GoWay {
  public:
	// `careful`: from cell to cell, no corner cut (after it got stuck).
	explicit GoWay(WalkGrid walkGrid, bool carefully = false) : grid(std::move(walkGrid)), careful(carefully) {}

	// The way from one point to the other; false when none leads to within `within` metres of the goal (end() is as
	// near as one gets).
	bool find(PlanPoint from, PlanPoint goal, float within);
	// Whether one can stand at the point at all: ground that is walked, not in a wall.
	[[nodiscard]] bool canStand(PlanPoint p) const { return grid.onGround(p.x, p.z) && !grid.inWall(p.x, p.z); }
	[[nodiscard]] PlanPoint end() const { return last; }
	// One update at `at`: the yaw to walk on (0 north, 90 west); none at the way's end.
	std::optional<float> steer(PlanPoint at);
	// Has walked STUCK_TICKS updates without coming on.
	[[nodiscard]] bool stuck() const { return still >= GoTuning::STUCK_TICKS; }

  private:
	WalkGrid grid;
	bool careful = false;
	std::vector<PlanPoint> way; // the next point last
	PlanPoint last{};
	float nearest = 0.f; // to the next point so far
	int still = 0;
};

#endif
