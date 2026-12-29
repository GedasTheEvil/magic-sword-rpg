// The party's movement (plan first-person-movement): walking and running on a region's ground, slopes, water, walls,
// steps, headroom, jumps, falls, footsteps.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/movement.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace {

using namespace BodyTuning;

constexpr float TICK = 1.f / 60.f;

// What a run of updates gave: the footsteps, the jumps and the highest landing.
struct Run {
	int footsteps = 0;
	int jumps = 0;
	int landings = 0;
	float highestFall = 0.f;
	float highestFeet = -1e9f;
};

// Holds `input` for `seconds` (the jump only on the first update), at 60 updates a second.
Run hold(const Ground& ground, Body& body, MoveInput input, float seconds) {
	Run run;
	for (float t = 0.f; t < seconds - TICK / 2.f; t += TICK) {
		const MoveEvents e = moveBody(ground, body, input, TICK);
		input.jump = false;
		run.footsteps += e.footsteps;
		run.jumps += e.jumped ? 1 : 0;
		if (e.landed) {
			run.landings++;
			run.highestFall = std::max(run.highestFall, *e.landed);
		}
		run.highestFeet = std::max(run.highestFeet, body.feet);
	}
	return run;
}

MoveInput forward(float yawDeg, bool run = false) {
	MoveInput in;
	in.forward = 1.f;
	in.yawDeg = yawDeg;
	in.run = run;
	return in;
}

// A 64 x 64 m region (32 cells a side) whose height at sample (i, j) is height(x, z) at its corner.
Region regionOf(const std::function<float(float, float)>& height, std::optional<float> water = std::nullopt) {
	Region r;
	r.width = r.depth = 32;
	r.text.water = water;
	for (int j = 0; j < r.depth; j++)
		for (int i = 0; i < r.width; i++) {
			r.heights.push_back(height(static_cast<float>(i) * CELL_METRES, static_cast<float>(j) * CELL_METRES));
			r.surfaces.push_back(SurfaceKind::Grass);
		}
	return r;
}

IndoorMap indoorOf(const std::string& sectors) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText("indoor test\ntextures stone stone stone\n" + sectors, errors);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	return map;
}

Body at(const Ground& ground, float x, float z, float feet = 0.f) {
	const std::optional<Body> body = placeBody(ground, x, z, feet);
	REQUIRE(body);
	return *body;
}

// Outdoors: on the ground, however high it is.
Body at(const OutdoorGround& ground, float x, float z) { return at(static_cast<const Ground&>(ground), x, z, 1e4f); }

// A 10 x 10 m room, floor 0, ceiling 4.
const std::string ROOM = "sector room floor 0 ceil 4 poly 0,0 10,0 10,10 0,10\n";

} // namespace

TEST_CASE("movement: the jump's numbers come from the body's") {
	CHECK(JUMP_SECONDS == doctest::Approx(0.75f));
	// Up for half the jump: the top is JUMP_UP.
	const float half = JUMP_SECONDS / 2.f;
	CHECK(JUMP_SPEED_UP * half - GRAVITY * half * half / 2.f == doctest::Approx(JUMP_UP));
	CHECK(maxGradient() == doctest::Approx(0.839f).epsilon(0.01));
}

TEST_CASE("movement: walking and running on flat ground, footsteps every stride") {
	const Region region = regionOf([](float, float) { return 3.f; });
	const OutdoorGround ground(region);
	Body body = at(ground, 32.f, 50.f);
	CHECK(body.feet == doctest::Approx(3.f));
	const Run walk = hold(ground, body, forward(0.f), 1.25f);
	CHECK(body.z == doctest::Approx(50.f - WALK_SPEED * 1.25f).epsilon(0.01)); // yaw 0 is north: z goes down
	CHECK(body.x == doctest::Approx(32.f));
	CHECK(walk.footsteps == 2); // 5 m, a step every 2 m

	hold(ground, body, forward(90.f, true), 1.f); // yaw 90 is west
	CHECK(body.x == doctest::Approx(32.f - RUN_SPEED).epsilon(0.01));

	MoveInput strafe;
	strafe.strafe = 1.f;
	strafe.yawDeg = 0.f;
	const float x = body.x;
	hold(ground, body, strafe, 0.5f);
	CHECK(body.x == doctest::Approx(x + WALK_SPEED / 2.f).epsilon(0.01)); // right of north is east
}

TEST_CASE("movement: the feet follow the ground up a hill and down") {
	const Region region = regionOf([](float, float z) { return (64.f - z) * 0.3f; }); // rises northward, 17 degrees
	const OutdoorGround ground(region);
	Body body = at(ground, 32.f, 50.f);
	hold(ground, body, forward(0.f), 2.f);
	CHECK(body.z == doctest::Approx(42.f).epsilon(0.01));
	CHECK(body.feet == doctest::Approx(region.heightAt(body.x, body.z)));
	CHECK(body.grounded);
	const Run down = hold(ground, body, forward(180.f), 2.f);
	CHECK(body.feet == doctest::Approx(region.heightAt(body.x, body.z)));
	CHECK(down.landings == 0); // walked down, not fallen
}

TEST_CASE("movement: a slope steeper than 40 degrees stops it going up; it slides along") {
	// Flat south of z 30, rising 1.5 m a metre (56 degrees) north of it.
	const Region region = regionOf([](float, float z) { return z < 30.f ? (30.f - z) * 1.5f : 0.f; });
	const OutdoorGround ground(region);
	Body body = at(ground, 32.f, 40.f);
	hold(ground, body, forward(0.f), 4.f);
	CHECK(body.z > 30.f - 1.f); // stopped at the foot of it
	CHECK(body.feet < 1.5f);

	// Walking north-west into it: it goes on west along the foot.
	const float x = body.x;
	hold(ground, body, forward(45.f), 1.f);
	CHECK(body.x < x - 2.f);
	CHECK(body.feet < 1.5f);
}

TEST_CASE("movement: it wades into shallow water and stops where it gets too deep") {
	// The ground falls eastward from 1 m at x 20 to -3 m at x 60; the water stands at 0.
	const Region region = regionOf([](float x, float) { return 1.f - std::max(0.f, x - 20.f) * 0.1f; }, 0.f);
	const OutdoorGround ground(region);
	Body body = at(ground, 20.f, 32.f);
	MoveInput east = forward(270.f);
	hold(ground, body, east, 10.f);
	CHECK(body.feet == doctest::Approx(-WADE_DEPTH).epsilon(0.05)); // as deep as it wades
	CHECK(body.x < 42.f);
	CHECK(treadOutdoors(region, body).water);
	hold(ground, body, forward(90.f), 3.f); // back west, out of the water
	CHECK(body.feet > 0.f);
	CHECK(!treadOutdoors(region, body).water);
}

TEST_CASE("water-walk: the spell carries it over deep water, at one height, and up the other shore") {
	// A lake from x 20 to 60, 3 m deep in the middle; the water stands at 0.
	const Region region = regionOf(
		[](float x, float) { return x < 20.f ? 1.f : std::abs(x - 40.f) * 0.2f - 3.f; },
		0.f
	);
	const OutdoorGround without(region), with(region, true);
	Body blocked = at(without, 18.f, 32.f);
	hold(without, blocked, forward(270.f), 15.f);
	CHECK(blocked.x < 31.f); // 1 m deep at 30
	Body body = at(with, 18.f, 32.f);
	hold(with, body, forward(270.f), 5.f); // 20 m
	CHECK(body.x > 36.f);
	CHECK(body.grounded);
	CHECK(body.feet == doctest::Approx(-WATER_SINK));
	CHECK(treadOutdoors(region, body).water); // it splashes
	CHECK_FALSE(without.footing(body.x, body.z, body.feet, STEP)); // the same place without the spell: none
	MoveInput jump;
	jump.jump = true;
	moveBody(with, body, jump, 0.1f);
	CHECK_FALSE(body.grounded);
	hold(with, body, MoveInput{}, 2.f);
	CHECK(body.grounded); // a jump lands on it
	CHECK(body.feet == doctest::Approx(-WATER_SINK));
	hold(with, body, forward(270.f), 5.f);
	CHECK(body.x > 54.f);
	hold(with, body, forward(270.f), 1.f);
	CHECK(body.feet > -WATER_SINK); // out on the far side
}

TEST_CASE("movement: the region's walk limit holds it") {
	const Region region = regionOf([](float, float) { return 0.f; });
	const OutdoorGround ground(region);
	Body body = at(ground, 32.f, WALK_INSET + 3.f);
	hold(ground, body, forward(0.f), 2.f);
	CHECK(body.z == doctest::Approx(WALK_INSET + RADIUS)); // plan region-borders
}

TEST_CASE("movement: a wall stops the body at its radius; walking at it slantwise slides along") {
	const IndoorMap map = indoorOf(ROOM);
	const IndoorGround ground(map);
	Body body = at(ground, 5.f, 5.f);
	hold(ground, body, forward(0.f), 3.f);
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
	CHECK(body.x == doctest::Approx(5.f));
	hold(ground, body, forward(45.f), 1.f); // north-west: along the north wall, west
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
	CHECK(body.x < 5.f - 2.f);
	hold(ground, body, forward(45.f), 3.f); // into the corner
	CHECK(body.x == doctest::Approx(RADIUS).epsilon(0.01));
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
}

TEST_CASE(
	"movement: an edge that joins no sector is a wall, whatever floor lies behind it (plan "
	"movement-unjoined-walls)"
) {
	// a's east edge and b's two west edges lie on one line but share no end points: they do not join.
	const IndoorMap map = indoorOf(
		"sector a floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nsector b floor 0.4 ceil 3 poly 4,0 8,0 8,4 4,4 4,2\n"
	);
	const IndoorGround ground(map);
	Body body = at(ground, 2.f, 1.f);
	hold(ground, body, forward(270.f), 2.f); // east into the wall
	CHECK(body.x == doctest::Approx(4.f - RADIUS).epsilon(0.01));
	CHECK(body.feet == doctest::Approx(0.f));
	MoveInput jump = forward(270.f);
	jump.jump = true;
	hold(ground, body, jump, 2.f);
	CHECK(body.x == doctest::Approx(4.f - RADIUS).epsilon(0.01));

	// From b's side as well: its west edges join nothing.
	body = at(ground, 6.f, 3.f, 0.4f);
	hold(ground, body, forward(90.f), 2.f);
	CHECK(body.x == doctest::Approx(4.f + RADIUS).epsilon(0.01));
	CHECK(body.feet == doctest::Approx(0.4f));
}

TEST_CASE("movement: steps up to 0.5 m, a higher one blocks; a jump clears 1 m") {
	// Three platforms north of a room, 0.4, 0.9 and 1.3 m up; the room's north edge split where they meet it.
	const IndoorMap map = indoorOf(
		"sector low floor 0.4 ceil 4 poly 0,-4 3,-4 3,0 0,0\nsector mid floor 0.9 ceil 4 poly 3,-4 6,-4 6,0 3,0\n"
		"sector high floor 1.3 ceil 4 poly 6,-4 10,-4 10,0 6,0\n"
		"sector room floor 0 ceil 4 poly 0,0 3,0 6,0 10,0 10,10 0,10\n"
	);
	const IndoorGround ground(map);

	Body body = at(ground, 1.5f, 3.f);
	hold(ground, body, forward(0.f), 2.f);
	CHECK(body.feet == doctest::Approx(0.4f)); // stepped up
	CHECK(body.z < 0.f);

	body = at(ground, 4.5f, 3.f);
	hold(ground, body, forward(0.f), 2.f);
	CHECK(body.feet == doctest::Approx(0.f)); // 0.9 m: too high to step
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
	MoveInput jump = forward(0.f);
	jump.jump = true;
	hold(ground, body, jump, 2.f);
	CHECK(body.feet == doctest::Approx(0.9f)); // jumped up onto it
	CHECK(body.z < 0.f);

	body = at(ground, 8.f, 1.f);
	const Run tried = hold(ground, body, jump, 2.f);
	CHECK(tried.jumps == 1);
	CHECK(tried.highestFeet == doctest::Approx(JUMP_UP).epsilon(0.03));
	CHECK(body.feet == doctest::Approx(0.f)); // 1.3 m: the jump does not reach it
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
}

TEST_CASE("movement: no headroom blocks; a ceiling stops a jump") {
	const IndoorMap map = indoorOf(
		"sector room floor 0 ceil 2.2 poly 0,0 4,0 4,10 0,10\nsector crawl floor 0 ceil 1.5 poly 4,0 8,0 8,10 4,10\n"
	);
	const IndoorGround ground(map);
	Body body = at(ground, 2.f, 5.f);
	hold(ground, body, forward(270.f), 2.f);
	CHECK(body.x == doctest::Approx(4.f - RADIUS).epsilon(0.01));
	MoveInput jump;
	jump.jump = true;
	const Run run = hold(ground, body, jump, 1.f);
	CHECK(run.highestFeet == doctest::Approx(2.2f - HEIGHT).epsilon(0.01));
	CHECK(body.grounded);
}

TEST_CASE("movement: walking off a ledge falls; the landing tells the height") {
	const IndoorMap map = indoorOf(
		"sector ledge floor 7 ceil 12 poly 0,0 4,0 4,10 0,10\nsector pit floor 0 ceil 12 poly 4,0 12,0 12,10 4,10\n"
	);
	const IndoorGround ground(map);
	Body body = at(ground, 2.f, 5.f, 7.f);
	CHECK(body.feet == doctest::Approx(7.f));
	const Run run = hold(ground, body, forward(270.f), 3.f);
	CHECK(run.landings == 1);
	CHECK(run.highestFall == doctest::Approx(7.f));
	CHECK(run.highestFall >= FALL_DAMAGE_FROM);
	CHECK(body.feet == doctest::Approx(0.f));
	CHECK(body.x > 5.f); // went on across while it fell

	// Back is a wall: 7 m up.
	hold(ground, body, forward(90.f), 3.f);
	CHECK(body.x == doctest::Approx(4.f + RADIUS).epsilon(0.01));
}

TEST_CASE("fall-damage: a jump on flat ground or down a metre step lands far under the fall that hurts") {
	const IndoorMap map = indoorOf(
		"sector ledge floor 1 ceil 12 poly 0,0 4,0 4,10 0,10\nsector pit floor 0 ceil 12 poly 4,0 12,0 12,10 4,10\n"
	);
	const IndoorGround ground(map);
	Body body = at(ground, 2.f, 5.f, 1.f);
	MoveInput in = forward(270.f, true);
	in.jump = true;
	const Run run = hold(ground, body, in, 2.f);
	CHECK(run.landings >= 1);
	CHECK(run.highestFall == doctest::Approx(2.f).epsilon(0.05));
}

TEST_CASE("movement: a jump crosses a 2.6 m gap, not a 3.4 m one") {
	for (const float gap : {2.6f, 3.4f}) {
		CAPTURE(gap);
		const std::string far = std::to_string(4.f + gap);
		const IndoorMap map = indoorOf(
			"sector near floor 0 ceil 6 poly 0,0 4,0 4,10 0,10\nsector pit floor -5 ceil 6 poly 4,0 " + far + ",0 " +
			far + ",10 4,10\nsector far floor 0 ceil 6 poly " + far + ",0 20,0 20,10 " + far + ",10\n"
		);
		const IndoorGround ground(map);
		Body body = at(ground, 3.9f, 5.f); // its centre at the edge
		MoveInput jump = forward(270.f, true);
		jump.jump = true;
		const Run run = hold(ground, body, jump, 1.5f);
		CHECK(run.jumps == 1);
		if (gap < JUMP_ACROSS)
			CHECK(body.feet == doctest::Approx(0.f));
		else
			CHECK(body.feet < -4.f);
	}
}

TEST_CASE("movement: under a gallery and on it") {
	const IndoorMap map = indoorOf(
		"sector hall floor 0 ceil 4 poly 0,0 10,0 10,4 0,4\nsector open floor 0 ceil 9 poly 0,4 10,4 10,10 0,10\n"
		"sector gallery floor 4 ceil 9 poly 0,0 10,0 10,4 0,4\n"
	);
	const IndoorGround ground(map);
	Body body = at(ground, 5.f, 8.f);
	hold(ground, body, forward(0.f), 2.f);
	CHECK(body.feet == doctest::Approx(0.f)); // walked in under it
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));

	body = at(ground, 5.f, 2.f, 4.f);
	CHECK(body.feet == doctest::Approx(4.f));
	const Run off = hold(ground, body, forward(180.f), 2.f); // south, off its edge into the hall
	CHECK(off.highestFall == doctest::Approx(4.f));
	CHECK(body.feet == doctest::Approx(0.f));
}

TEST_CASE("movement: the tread indoors is the floor texture's surface") {
	const IndoorMap map = indoorOf(ROOM + "sector side floor 0 ceil 4 floor-tex slabs poly 10,0 14,0 14,10 10,10\n");
	Tables tables;
	tables.textures.push_back({"stone", "indoor/stone", SurfaceKind::Rock, 1});
	tables.textures.push_back({"slabs", "indoor/slabs", SurfaceKind::Road, 2});
	const IndoorGround ground(map);
	Body body = at(ground, 5.f, 5.f);
	CHECK(treadIndoors(map, tables, body).surface == SurfaceKind::Rock);
	hold(ground, body, forward(270.f), 2.f);
	CHECK(body.x > 10.f);
	CHECK(treadIndoors(map, tables, body).surface == SurfaceKind::Road);
}

TEST_CASE("movement: through the test dungeon: the corridor, the stairs up to the gallery, the ramp down") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const std::optional<IndoorMap> map = loadIndoor(
		Paths::findDir(CONTENT_DIR "maps", "test-dungeon"),
		*tables,
		errors
	);
	REQUIRE(map);
	const IndoorGround ground(*map);
	const Entrance& in = map->entrances.front();
	Body body = at(ground, in.x, in.z, in.y);

	hold(ground, body, forward(0.f), 3.75f); // north up the corridor into the hall: z 26 to 11
	CHECK(body.z == doctest::Approx(11.f).epsilon(0.01));
	hold(ground, body, forward(270.f), 2.25f); // east to the stair foot: x 4 to 13
	CHECK(body.x == doctest::Approx(13.f).epsilon(0.01));
	const Run up = hold(ground, body, forward(0.f), 3.f); // north up the ten steps, to the wall
	CHECK(up.landings == 0);
	CHECK(body.feet == doctest::Approx(4.f));
	CHECK(body.z == doctest::Approx(RADIUS).epsilon(0.01));
	hold(ground, body, forward(90.f), 2.f); // west onto the gallery
	CHECK(body.x < 12.f - 4.f);
	CHECK(body.feet == doctest::Approx(4.f));
	CHECK(map->sectors[static_cast<size_t>(body.sector)].id == "gallery");

	// The hall's east wall, the steps behind it (plan movement-unjoined-walls): walking and jumping stop at it.
	body = at(ground, 10.f, 9.7f);
	hold(ground, body, forward(270.f), 2.f);
	CHECK(body.x == doctest::Approx(12.f - RADIUS).epsilon(0.01));
	CHECK(body.feet == doctest::Approx(0.f));
	body = at(ground, 9.5f, 3.9f, 4.f); // the gallery's east end, a running jump towards step6 behind the wall
	MoveInput leap = forward(225.f, true);
	leap.jump = true;
	for (int i = 0; i < 300 && !moveBody(ground, body, leap, TICK).landed; i++)
		leap.jump = false;
	CHECK(body.x == doctest::Approx(12.f - RADIUS).epsilon(0.01)); // landed in the hall, against its wall
	CHECK(body.feet == doctest::Approx(0.f));

	body = at(ground, 4.f, 24.f);
	hold(ground, body, forward(90.f), 4.f); // west down the ramp into the crypt
	CHECK(body.x < -9.f);
	CHECK(body.feet == doctest::Approx(-2.f));
}
