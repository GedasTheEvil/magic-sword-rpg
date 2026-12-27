// The ways up to the hill forts, the castles and the towns' heights on the shipped maps (plan kernave-castle-ramp):
// from below to every door and everybody on top there is a way on the walk grid, and the party walks up the duke's
// ramp.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/go_way.h"
#include "../../src/world/links.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/movement.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/walk_grid.h"
#include "../../src/world/walkers.h"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr float TICK = 0.016f;
constexpr PlanPoint FOOT{273.f, 275.5f}; // of the duke's ramp, on the gate's middle line
constexpr PlanPoint GATE{227.9f, 229.9f};
constexpr PlanPoint HALL{219.1f, 221.1f}; // its door
constexpr float CELL_SLACK = 0.75f; // metres from a way's end, a cell's middle, to the cell's corner: before a porch

struct Land {
	Region region;
	std::vector<Obstacle> walls; // the decor's boxes, as the tables give them
};

Land land(const std::string& map) {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", map), *tables, errors);
	REQUIRE(region);
	std::vector<Obstacle> walls;
	for (const PlacedDecor& d : region->text.decor)
		if (const DecorRow* row = tables->decorRow(d.id); row->box.solid)
			for (const CollisionBox& b : row->box.boxes)
				walls.push_back({b, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	return {std::move(*region), std::move(walls)};
}

} // namespace

TEST_CASE("kernave-castle-ramp: from the ramp's foot a way leads to the duke's hall") {
	const Land kernave = land("kernave");
	GoWay way(WalkGrid(kernave.region, kernave.walls));
	const bool found = way.find(FOOT, HALL, Links::USE_REACH);
	CAPTURE(way.end().x);
	CAPTURE(way.end().z);
	CHECK(found);
}

TEST_CASE("kernave-castle-ramp: forward held, the party walks up the ramp and through the gate, no jump") {
	const Land kernave = land("kernave");
	const OutdoorGround bare(kernave.region);
	const ObstacleGround ground(bare, kernave.walls);
	Body body;
	body.x = FOOT.x;
	body.z = FOOT.z;
	body.feet = kernave.region.heightAt(FOOT.x, FOOT.z);
	MoveInput in;
	in.forward = 1.f;
	in.yawDeg = 45.f; // north-west, up the ramp
	const auto ticks = static_cast<int>(70.f / BodyTuning::WALK_SPEED / TICK); // 70 m: past the gate, before the hall
	for (int i = 0; i < ticks; i++)
		moveBody(ground, body, in, TICK);
	CAPTURE(body.x);
	CAPTURE(body.z);
	CHECK(body.x < GATE.x - 2.f);
	CHECK(body.z < GATE.z - 2.f);
	CHECK(body.feet == doctest::Approx(kernave.region.heightAt(GATE.x, GATE.z)).epsilon(0.01));
}

// Every ramp of every region, the hill forts', the castles' and the towns': what stands on top is reached from below.
TEST_CASE("kernave-castle-ramp: a way leads from each region's start to its every door and person") {
	int maps = 0;
	for (const auto& dir : std::filesystem::directory_iterator(CONTENT_DIR "maps/regions")) {
		const std::string map = dir.path().filename().string();
		CAPTURE(map);
		const Land there = land(map);
		REQUIRE(there.region.text.start);
		const PlanPoint start{there.region.text.start->x, there.region.text.start->z};
		GoWay way(WalkGrid(there.region, there.walls));
		const auto check = [&](const std::string& what, PlanPoint at, float within) {
			CAPTURE(what);
			CAPTURE(at.x);
			CAPTURE(at.z);
			const bool found = way.find(start, at, within);
			CAPTURE(way.end().x);
			CAPTURE(way.end().z);
			CHECK(found);
		};
		for (const auto& d : there.region.text.doors)
			check(d.screen.empty() ? d.map : d.screen, {d.x, d.z}, Links::USE_REACH + CELL_SLACK);
		for (const PlacedWalker& w : there.region.text.walkers)
			check(w.id, {w.x, w.z}, WalkerTuning::TALK_REACH);
		maps++;
	}
	CHECK(maps >= 5);
}
