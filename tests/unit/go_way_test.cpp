// The way a scenario's `go` walks (plan scenario-goto): the party's own movement, turned by GoWay each update, gets
// round a house to the point behind it and through a pen's gap; a place walled in, in a wall or off the walked ground
// is refused before the first step; one pressed against something is stuck.
#include "../../external/doctest/doctest.h"
#include "../../src/world/collision.h"
#include "../../src/world/go_way.h"
#include "../../src/world/movement.h"
#include <cmath>
#include <optional>
#include <vector>

namespace {

constexpr float TICK = 0.016f;

// A flat 128 x 128 m region at height 0, no water.
Region flat() {
	Region r;
	r.width = r.depth = 64;
	r.heights.assign(64 * 64, 0.f);
	r.surfaces.assign(64 * 64, SurfaceKind::Grass);
	return r;
}

// A box of a house, 10 x 6 m, its middle at (60, 60).
std::vector<Obstacle> house() { return {{CollisionBox{5.f, 3.f, 0.f, 0.f, 4.f}, 60.f, 0.f, 60.f, 0.f}}; }

// Four walls round (60, 60), 8 m a side; `open`: without the south one.
std::vector<Obstacle> pen(bool open) {
	const CollisionBox wall{4.2f, 0.1f, 0.f, 0.f, 2.f};
	std::vector<Obstacle> all{
		{wall, 60.f, 0.f, 56.f, 0.f},
		{wall, 56.f, 0.f, 60.f, 90.f},
		{wall, 64.f, 0.f, 60.f, 90.f}
	};
	if (!open)
		all.push_back({wall, 60.f, 0.f, 64.f, 0.f});
	return all;
}

struct Walked {
	Body body;
	bool stuck = false;
	int ticks = 0;
};

// The party walks the way with its own movement among `walls`, as the scenario runner has it.
Walked follow(GoWay& way, const Region& region, const std::vector<Obstacle>& walls, PlanPoint from) {
	const OutdoorGround bare(region);
	const ObstacleGround ground(bare, walls);
	Walked w;
	w.body.x = from.x;
	w.body.z = from.z;
	for (; w.ticks < 5000; w.ticks++) {
		const std::optional<float> yaw = way.steer({w.body.x, w.body.z});
		w.stuck = way.stuck();
		if (!yaw || w.stuck)
			return w;
		MoveInput in;
		in.forward = 1.f;
		in.yawDeg = *yaw;
		moveBody(ground, w.body, in, TICK);
	}
	return w;
}

float distance(const Body& b, PlanPoint p) { return std::hypot(b.x - p.x, b.z - p.z); }

} // namespace

TEST_CASE("Go: round a house to the point behind it, no step into it (plan scenario-goto)") {
	const Region region = flat();
	const PlanPoint from{60.f, 70.f}, to{60.3f, 55.7f};
	for (const bool careful : {false, true}) {
		CAPTURE(careful);
		GoWay way(WalkGrid(region, house()), careful);
		REQUIRE(way.find(from, to, GoTuning::NEAR_ENOUGH));
		const Walked w = follow(way, region, house(), from);
		CHECK_FALSE(w.stuck);
		CHECK(distance(w.body, to) <= GoTuning::ARRIVED);
		CHECK(w.ticks * TICK * BodyTuning::WALK_SPEED < 30.f); // no more than the way round it
	}
}

TEST_CASE("Go: a place walled in has no way, one with a gap has (plan scenario-goto)") {
	const Region region = flat();
	const PlanPoint from{60.f, 50.f}, inside{60.f, 58.f};
	GoWay shut(WalkGrid(region, pen(false)));
	CHECK(shut.canStand(inside));
	CHECK_FALSE(shut.find(from, inside, GoTuning::NEAR_ENOUGH));
	CHECK(shut.end().z < 56.f); // as near as it gets: outside
	GoWay open(WalkGrid(region, pen(true)));
	REQUIRE(open.find(from, inside, GoTuning::NEAR_ENOUGH));
	const Walked w = follow(open, region, pen(true), from);
	CHECK_FALSE(w.stuck);
	CHECK(distance(w.body, inside) <= GoTuning::ARRIVED);
}

TEST_CASE("Go: nobody stands in a wall or off the map (plan scenario-goto)") {
	const GoWay way(WalkGrid(flat(), house()));
	CHECK_FALSE(way.canStand({60.f, 60.f}));
	CHECK_FALSE(way.canStand({-5.f, 60.f}));
	CHECK(way.canStand({60.f, 70.f}));
}

TEST_CASE("Go: stuck at what the grid does not know (plan scenario-goto)") {
	const Region region = flat();
	const PlanPoint from{60.f, 70.f}, to{60.f, 50.f};
	GoWay way(WalkGrid(region, {}));
	REQUIRE(way.find(from, to, GoTuning::NEAR_ENOUGH));
	const Walked w = follow(way, region, house(), from);
	CHECK(w.stuck);
	CHECK(w.body.z > 63.f); // before the house still
}

TEST_CASE("Go: already there, no step (plan scenario-goto)") {
	GoWay way(WalkGrid(flat(), {}));
	REQUIRE(way.find({60.f, 60.f}, {60.05f, 60.f}, GoTuning::NEAR_ENOUGH));
	CHECK_FALSE(way.steer({60.f, 60.f}).has_value());
}
