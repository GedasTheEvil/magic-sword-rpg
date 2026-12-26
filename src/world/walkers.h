#ifndef WALKERS_H
#define WALKERS_H

#include "collision.h"
#include "monsters.h"
#include "movement.h"
#include "region.h"
#include "tables.h"
#include "../core/rng.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The villagers walking a region (plan village-walkers, design.md Maps): each walks to a random point within its
// radius of its place, or along its path's points in turn (there and back), over the walkable grid (no water, no steep
// slopes, round the houses: the monsters' WalkGrid), stops and stands a while; it waits while the party or another
// walker is in its way. Talked to, it turns to the party. GL-free; tests/unit/walkers_test.cpp. The game draws them
// (src/game/villagers.h).

namespace WalkerTuning {
constexpr float PAUSE = 4.f; // seconds it stands at a goal (a random part of it more)
constexpr float RADIUS = 0.3f; // metres round its middle: its footprint
constexpr float KEEP_OFF = 0.6f; // metres it keeps between its edge and the party's, or another walker's
constexpr float WAIT_LIMIT = 3.f; // seconds it waits for its way to clear, then it picks another goal
constexpr float STUCK_LIMIT = 1.f; // seconds it pushes at something in its way (plan creatures-fences), then it stands
constexpr float TURN_SPEED = 360.f; // degrees a second it turns towards where it walks
constexpr float ARRIVED = 0.3f; // metres from a point it counts as there
constexpr float TALK_REACH = 2.5f; // metres from the party to a walker's edge for talking (as a door's reach)
constexpr float TALK_HALF_DEG = 60.f; // within this of the way the party looks
} // namespace WalkerTuning

enum class WalkerState : std::uint8_t { Stand, Walk, Wait };

struct Walker {
	const NpcRow* row = nullptr;
	std::string key; // its walker line's (lineKey on the npc id): "villager:2"; its kill is remembered by it
	float x = 0.f, y = 0.f, z = 0.f; // its feet's middle
	float yawDeg = 0.f; // 0 north, anticlockwise from above (as the model is drawn, less its facing)
	float homeX = 0.f, homeZ = 0.f;
	float radius = 0.f; // its wander round home; 0 with a path: it walks the path
	std::optional<float> watch; // the way it looks while it stands its watch (its line's `yaw`; plan leitis-guards)
	std::vector<PlanPoint> points; // its path's points (home first); empty: it wanders
	int next = 0; // the path point it walks to...
	int step = 1; // ...and which way it goes along the path
	WalkerState state = WalkerState::Stand;
	float timer = 0.f; // seconds left standing; waited so far
	float stuck = 0.f; // seconds it has walked without coming on
	float goalX = 0.f, goalZ = 0.f;
	std::vector<PlanPoint> route; // the cells' middles to the goal, the next last
	bool settled = false; // a follower who stays here (plan hirelings), not at a `walker` line's place
};

class Walkers {
  public:
	Walkers() = default;
	// The region's placed walkers (its `walker` lines; their rows checked by checkRegionIds), standing at their
	// places, with a walk grid over the decor's boxes.
	Walkers(const Region& region, const Tables& tables, const std::vector<Obstacle>& decor, std::uint64_t seed);

	std::vector<Walker> all;

	// Who stands where now (plan hirelings): a walker `away` is not in the streets; one no longer away is back at its
	// place; each of `settled` stands at its point (its own line's walker is away then). True when `all` changed:
	// indices and pointers into it are stale.
	struct Settled {
		const NpcRow* row = nullptr;
		float x = 0.f, z = 0.f;
	};
	bool arrange(
		const Region& region,
		const std::function<bool(const std::string&)>& away,
		const std::vector<Settled>& settled
	);
	// All leave for good (a fight): none comes back by arrange.
	void clear();

	// One update of `seconds` (at most 0.1 counts) on the ground (the region's with the decor's boxes).
	void update(const Region& region, const Ground& ground, const PartySpot& party, float seconds);
	// Walker i turns to the party, stops and stands (the talk box opens: the world holds still).
	void talkTo(int i, const PartySpot& party);
	// The walker nearest the party within TALK_REACH of its body, within TALK_HALF_DEG of yawDeg; -1: none.
	[[nodiscard]] int inReach(const PartySpot& party, float yawDeg) const;
	// The walker nearest the party within `reach` metres of its body, its middle within halfDeg of yawDeg (Q's target,
	// plan village-walkers); -1: none. Its distance to `distance`.
	[[nodiscard]] int inView(const PartySpot& party, float yawDeg, float reach, float halfDeg, float* distance) const;
	// Their boxes, for the party's movement (they block it, as monsters).
	void addObstacles(std::vector<Obstacle>& out) const;

  private:
	std::vector<Walker> away_; // as they stood at their places
	bool over_ = false;
	WalkGrid grid;
	Rng rng;
	void pickGoal(Walker& w);
	[[nodiscard]] bool blocked(size_t i, float aheadX, float aheadZ, const PartySpot& party) const;
};

#endif
