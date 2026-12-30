// Collision boxes of placed models and monsters (plan object-collision): the party walks round them, steps onto a low
// one, jumps over one the jump clears and lands on a wide one, and a tall one blocks.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/tables.h"
#include "../../src/world/decor_row.h"
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace BodyTuning;

constexpr float TICK = 1.f / 60.f;

// Holds `input` for `seconds` (the jump only on the first update); the highest the feet were.
float hold(const Ground& ground, Body& body, MoveInput input, float seconds) {
	float highest = body.feet;
	for (float t = 0.f; t < seconds - TICK / 2.f; t += TICK) {
		moveBody(ground, body, input, TICK);
		input.jump = false;
		highest = std::max(highest, body.feet);
	}
	return highest;
}

MoveInput north(bool jump = false) {
	MoveInput in;
	in.forward = 1.f;
	in.jump = jump;
	return in;
}

// A flat 64 x 64 m region at height 0.
Region flat() {
	Region r;
	r.width = r.depth = 32;
	r.heights.assign(32 * 32, 0.f);
	r.surfaces.assign(32 * 32, SurfaceKind::Grass);
	return r;
}

// A box `width` (x) by `depth` (z) and `height` high, its middle at (x, z) on the ground, not turned.
Obstacle boxAt(float x, float z, float width, float depth, float height) {
	return {CollisionBox{width / 2.f, depth / 2.f, 0.f, 0.f, height}, x, 0.f, z, 0.f};
}

// The body at (x, z) on the flat ground.
Body standing(const Ground& ground, float x, float z) {
	const std::optional<Body> body = placeBody(ground, x, z, 0.f);
	REQUIRE(body);
	return *body;
}

} // namespace

TEST_CASE("collision: a circle against a turned box") {
	Obstacle square = boxAt(0.f, 0.f, 2.f, 2.f, 3.f);
	// Not turned: a circle near the corner overlaps it and goes out along the diagonal.
	const std::optional<PlanPoint> out = square.pushCircle(1.2f, 1.2f, 0.4f);
	REQUIRE(out);
	CHECK(std::hypot(out->x - 1.f, out->z - 1.f) == doctest::Approx(0.4f));
	CHECK(!square.pushCircle(1.5f, 0.f, 0.4f)); // a face 0.5 away: clear
	// Turned 45 degrees: its corner points east, 1.41 m out; the circle near the old corner is clear, one east is not.
	square.yawDeg = 45.f;
	CHECK(!square.pushCircle(1.2f, 1.2f, 0.4f));
	const std::optional<PlanPoint> east = square.pushCircle(1.7f, 0.f, 0.4f);
	REQUIRE(east);
	CHECK(east->x == doctest::Approx(std::sqrt(2.f) + 0.4f).epsilon(0.01));
	CHECK(east->z == doctest::Approx(0.f).epsilon(0.01));
	CHECK(square.contains(1.3f, 0.f));
	CHECK(!square.contains(1.f, 1.f));
	// A centre inside goes out through the nearest face.
	const Obstacle wide = boxAt(0.f, 0.f, 4.f, 2.f, 3.f);
	const std::optional<PlanPoint> inside = wide.pushCircle(0.5f, 0.7f, 0.4f);
	REQUIRE(inside);
	CHECK(inside->x == doctest::Approx(0.5f));
	CHECK(inside->z == doctest::Approx(1.4f));
}

TEST_CASE("collision: the box of a model from its extents, at its scale") {
	const CollisionBox box = boxOfExtents(-0.2f, 0.6f, -0.5f, 0.5f, 0.9f, 2.f);
	CHECK(box.halfX == doctest::Approx(0.8f));
	CHECK(box.halfZ == doctest::Approx(1.f));
	CHECK(box.offX == doctest::Approx(0.4f));
	CHECK(box.offZ == doctest::Approx(0.f));
	CHECK(box.height == doctest::Approx(1.8f));
}

TEST_CASE("collision: a tall box blocks, and a glancing walk slides along it") {
	const Region region = flat();
	const OutdoorGround outdoor(region);
	const std::vector<Obstacle> boxes = {boxAt(32.f, 30.f, 4.f, 1.f, 2.f)}; // its south face at z 30.5
	const ObstacleGround ground(outdoor, boxes);
	Body body = standing(ground, 32.f, 34.f);
	hold(ground, body, north(), 2.f);
	CHECK(body.z == doctest::Approx(30.5f + RADIUS).epsilon(0.001));
	CHECK(body.x == doctest::Approx(32.f));
	// A jump does not clear 2 m.
	hold(ground, body, north(true), 1.f);
	CHECK(body.z >= 30.5f + RADIUS - 0.01f);
	// Walking north-west into it: on west along its face, then round its corner.
	MoveInput glancing = north();
	glancing.yawDeg = 30.f;
	hold(ground, body, glancing, 1.f);
	CHECK(body.x < 32.f - 1.5f);
	CHECK(body.z == doctest::Approx(30.5f + RADIUS).epsilon(0.001));
	hold(ground, body, glancing, 1.f);
	CHECK(body.z < 30.f); // past the corner at x 30
}

TEST_CASE("collision: a box lower than the step is stepped onto, and off") {
	const Region region = flat();
	const OutdoorGround outdoor(region);
	const std::vector<Obstacle> boxes = {boxAt(32.f, 30.f, 2.f, 2.f, 0.4f)};
	const ObstacleGround ground(outdoor, boxes);
	Body body = standing(ground, 32.f, 33.f);
	hold(ground, body, north(), 0.75f); // 3 m: on top
	CHECK(body.z == doctest::Approx(30.f).epsilon(0.01));
	CHECK(body.feet == doctest::Approx(0.4f));
	hold(ground, body, north(), 1.f); // off its far side, a step down
	CHECK(body.feet == doctest::Approx(0.f));
	CHECK(body.grounded);
}

TEST_CASE("collision: the jump clears a 0.8 m box, and lands on a wide one") {
	const Region region = flat();
	const OutdoorGround outdoor(region);
	// 0.4 m deep, its near face 1.3 m ahead of the take-off: the body clears it at the top of the jump.
	const std::vector<Obstacle> low = {boxAt(32.f, 40.f - 1.5f, 3.f, 0.4f, 0.8f)};
	const ObstacleGround over(outdoor, low);
	Body body = standing(over, 32.f, 40.f);
	CHECK(hold(over, body, north(), 1.f) == doctest::Approx(0.f)); // walking: it blocks
	CHECK(body.z == doctest::Approx(38.7f + RADIUS).epsilon(0.001));
	body = standing(over, 32.f, 40.f);
	hold(over, body, north(true), 1.f);
	CHECK(body.z < 38.3f - RADIUS); // over and beyond
	CHECK(body.feet == doctest::Approx(0.f));
	CHECK(body.grounded);

	// 2 m deep: it lands on top and stands there.
	const std::vector<Obstacle> wide = {boxAt(32.f, 40.f - 2.3f, 3.f, 2.f, 0.8f)};
	const ObstacleGround onto(outdoor, wide);
	body = standing(onto, 32.f, 40.f);
	hold(onto, body, north(true), 0.75f);
	CHECK(body.grounded);
	CHECK(body.feet == doctest::Approx(0.8f));
	CHECK(wide[0].contains(body.x, body.z));
}

TEST_CASE("collision: a tree blocks with its trunk, not its crown") {
	MapErrors errors("decor.tsv");
	const std::vector<DecorRow> rows = parseDecor("id\tname\tmodel\tbox\ntree_oak\tOak\ttree_oak\t1.2 1.2 4\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].box.boxes.size() == 1);
	const Region region = flat();
	const OutdoorGround outdoor(region);
	const std::vector<Obstacle> tree = {{rows[0].box.boxes[0], 32.f, 0.f, 30.f, 0.f}};
	const ObstacleGround ground(outdoor, tree);
	Body body = standing(ground, 32.f, 36.f);
	hold(ground, body, north(), 2.f);
	CHECK(body.z == doctest::Approx(30.f + 0.6f + RADIUS).epsilon(0.001)); // stopped at the trunk
	// 1.5 m to its side, under the crown: on past it.
	body = standing(ground, 33.5f, 36.f);
	hold(ground, body, north(), 2.f);
	CHECK(body.z == doctest::Approx(28.f).epsilon(0.01));
}

TEST_CASE("collision: a dead monster's body lets the party through") {
	const Region region = flat();
	const OutdoorGround outdoor(region);
	std::vector<Obstacle> rat = {boxAt(32.f, 30.f, 0.6f, 1.2f, 0.6f)};
	const ObstacleGround ground(outdoor, rat);
	Body body = standing(ground, 32.f, 33.f);
	hold(ground, body, north(), 1.f);
	CHECK(body.z == doctest::Approx(30.6f + RADIUS).epsilon(0.001)); // alive: 0.6 m is over the step
	rat[0].blocks = false;
	hold(ground, body, north(), 1.f);
	CHECK(body.z < 28.f);
	CHECK(body.feet == doctest::Approx(0.f));
}

TEST_CASE("collision: a low monster blocks a walk, is jumped over, never stood on") {
	const Region region = flat();
	const OutdoorGround outdoor(region);
	std::vector<Obstacle> rat = {boxAt(32.f, 38.5f, 1.2f, 0.4f, 0.3f)}; // lower than the step
	rat[0].floor = false;
	const ObstacleGround ground(outdoor, rat);
	Body body = standing(ground, 32.f, 40.f);
	hold(ground, body, north(), 1.f);
	CHECK(body.z == doctest::Approx(38.7f + RADIUS).epsilon(0.001));
	CHECK(body.feet == doctest::Approx(0.f));
	body = standing(ground, 32.f, 40.f);
	hold(ground, body, north(true), 1.f);
	CHECK(body.z < 38.3f - RADIUS); // over it
	CHECK(body.feet == doctest::Approx(0.f));
	// Dropped onto it: it slides off, to the ground.
	std::optional<Body> above = placeBody(outdoor, 32.f, 38.5f, 0.f);
	REQUIRE(above);
	above->feet = 1.f;
	above->grounded = false;
	hold(ground, *above, MoveInput{}, 1.f);
	CHECK(above->feet == doctest::Approx(0.f));
	CHECK(!rat[0].contains(above->x, above->z));
}

TEST_CASE("collision: the box column") {
	MapErrors errors("decor.tsv");
	const std::vector<DecorRow> rows = parseDecor(
		"id\tname\tmodel\tbox\n"
		"a\tA\tm\t\n"
		"b\tB\tm\tnone\n"
		"c\tC\tm\t1 2 3 0.5 -1\n"
		"d\tD\tm\t1 1 4 -2 0; 1 1 4 2 0\n",
		errors
	);
	REQUIRE(errors.empty());
	REQUIRE(rows.size() == 4);
	CHECK(rows[0].box.solid);
	CHECK(rows[0].box.boxes.empty());
	CHECK(!rows[1].box.solid);
	REQUIRE(rows[2].box.boxes.size() == 1);
	CHECK(rows[2].box.boxes[0].halfZ == doctest::Approx(1.f));
	CHECK(rows[2].box.boxes[0].offZ == doctest::Approx(-1.f));
	CHECK(rows[2].box.boxes[0].height == doctest::Approx(3.f));
	// Plan village-buildings: several boxes split by `;` (a gate's two towers).
	REQUIRE(rows[3].box.boxes.size() == 2);
	CHECK(rows[3].box.boxes[0].offX == doctest::Approx(-2.f));
	CHECK(rows[3].box.boxes[1].offX == doctest::Approx(2.f));
	for (const char* bad : {"1 2", "1 2 3 4", "0 1 1", "1 1 1 0 0 9", "box", "1 1 1;", "1 1 1; 1 2", ";1 1 1"}) {
		MapErrors e("decor.tsv");
		parseDecor(std::string("id\tname\tmodel\tbox\nd\tD\tm\t") + bad + "\n", e);
		CHECK_MESSAGE(e.all().size() == 1, bad);
	}
}

// Plan village-buildings (its scenarios' checks, parked in tests/scenarios/solved/): the real decor rows placed at
// (32, 30) on flat ground, not turned (their fronts face south, +z); the party walks north at them from the south.
namespace {

std::vector<Obstacle> placedRow(const Tables& tables, const char* id, float x, float z) {
	const DecorRow* row = tables.decorRow(id);
	REQUIRE(row != nullptr);
	std::vector<Obstacle> out;
	for (const CollisionBox& box : row->box.boxes)
		out.push_back({box, x, 0.f, z, 0.f});
	return out;
}

} // namespace

TEST_CASE("collision: the village buildings") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const Region region = flat();
	const OutdoorGround outdoor(region);
	SUBCASE("a log house's wall blocks at its front (z 32.5)") {
		const std::vector<Obstacle> house = placedRow(*tables, "log_house", 32.f, 30.f);
		const ObstacleGround ground(outdoor, house);
		Body body = standing(ground, 32.f, 36.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(32.5f + RADIUS).epsilon(0.001));
	}
	SUBCASE("the granary's gallery blocks (its front at z 33.4)") {
		const std::vector<Obstacle> granary = placedRow(*tables, "granary", 32.f, 30.f);
		const ObstacleGround ground(outdoor, granary);
		Body body = standing(ground, 32.f, 37.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.67f + 2.725f + RADIUS).epsilon(0.001));
	}
	SUBCASE("the smithy's open front lets the party in, up to its back wall") {
		const std::vector<Obstacle> smithy = placedRow(*tables, "smithy", 32.f, 30.f);
		const ObstacleGround ground(outdoor, smithy);
		Body body = standing(ground, 32.f, 36.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f - 2.5f + 0.2f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.f));
	}
	SUBCASE("the elder's porch floor is a step up, the house's front stops the party on it") {
		const std::vector<Obstacle> elder = placedRow(*tables, "log_house_elder", 32.f, 30.f);
		const ObstacleGround ground(outdoor, elder);
		Body body = standing(ground, 32.f, 38.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f + 3.25f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.3f));
	}
	SUBCASE("the pier's deck carries the party") {
		const std::vector<Obstacle> pier = placedRow(*tables, "pier", 32.f, 20.f);
		const ObstacleGround ground(outdoor, pier);
		Body body = standing(ground, 32.f, 30.f);
		hold(ground, body, north(), 1.2f);
		CHECK(body.z < 26.f);
		CHECK(body.grounded);
		CHECK(body.feet == doctest::Approx(0.35f));
	}
	SUBCASE("the smock mill's stone base blocks (plan village-props, its front at z 33.45)") {
		const std::vector<Obstacle> mill = placedRow(*tables, "windmill", 32.f, 30.f);
		const ObstacleGround ground(outdoor, mill);
		Body body = standing(ground, 32.f, 37.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f + 3.45f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.f));
	}
	SUBCASE("the post mill's trestle blocks under its sails, the sails do not (plan windmill-sails, z 32.4)") {
		std::vector<Obstacle> mill = placedRow(*tables, "windmill_post", 32.f, 30.f);
		for (const Obstacle& sails : placedRow(*tables, "windmill_post_sails", 32.f, 30.f))
			mill.push_back(sails);
		const ObstacleGround ground(outdoor, mill);
		Body body = standing(ground, 32.f, 37.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f + 2.4f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.f));
	}
	SUBCASE("plan peoples-houses: up the izba's step and porch to its door") {
		const std::vector<Obstacle> izba = placedRow(*tables, "izba", 32.f, 30.f);
		const ObstacleGround ground(outdoor, izba);
		Body body = standing(ground, 32.f, 38.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f + 3.85f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.6f));
	}
	SUBCASE("plan peoples-houses: the timber-framed house stops the party at its ground floor, under the jetty") {
		const std::vector<Obstacle> house = placedRow(*tables, "timber_frame_house", 32.f, 30.f);
		const ObstacleGround ground(outdoor, house);
		Body body = standing(ground, 32.f, 38.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z == doctest::Approx(30.f + 3.9f + RADIUS).epsilon(0.001));
		CHECK(body.feet == doctest::Approx(0.f));
	}
	SUBCASE("plan peoples-houses: the church's tower stops the party at its door, the nave beside it") {
		const std::vector<Obstacle> church = placedRow(*tables, "wooden_church", 32.f, 30.f);
		const ObstacleGround ground(outdoor, church);
		Body door = standing(ground, 32.f, 41.f);
		hold(ground, door, north(), 3.f);
		CHECK(door.z == doctest::Approx(30.f + 7.5f + RADIUS).epsilon(0.001));
		Body beside = standing(ground, 34.8f, 41.f);
		hold(ground, beside, north(), 3.f);
		CHECK(beside.z == doctest::Approx(30.f + 4.f + RADIUS).epsilon(0.001));
	}
	SUBCASE("plan stone-church: the brick church stops the party at its door, beside the tower at the nave") {
		const std::vector<Obstacle> church = placedRow(*tables, "stone_church", 32.f, 30.f);
		const ObstacleGround ground(outdoor, church);
		Body door = standing(ground, 32.f, 44.f);
		hold(ground, door, north(), 3.f);
		CHECK(door.z == doctest::Approx(30.f + 11.42f + RADIUS).epsilon(0.001));
		Body beside = standing(ground, 36.4f, 44.f);
		hold(ground, beside, north(), 4.f);
		CHECK(beside.z == doctest::Approx(30.f + 5.75f + RADIUS).epsilon(0.001));
	}
	SUBCASE("plan slavic-kremlin: the gate lets the party through, the porch steps up, the rampart keeps it out") {
		const std::vector<Obstacle> gate = placedRow(*tables, "kremlin_gate", 32.f, 30.f);
		Body through = standing(ObstacleGround(outdoor, gate), 32.f, 38.f);
		hold(ObstacleGround(outdoor, gate), through, north(), 4.f);
		CHECK(through.z < 25.f);
		const std::vector<Obstacle> terem = placedRow(*tables, "kremlin_terem", 32.f, 30.f);
		Body door = standing(ObstacleGround(outdoor, terem), 32.f, 39.f);
		hold(ObstacleGround(outdoor, terem), door, north(), 4.f);
		CHECK(door.z == doctest::Approx(30.f + 3.75f + RADIUS).epsilon(0.001));
		CHECK(door.feet == doctest::Approx(0.6f));
		const std::vector<Obstacle> wall = placedRow(*tables, "kremlin_wall", 32.f, 30.f);
		Body bank = standing(ObstacleGround(outdoor, wall), 32.f, 36.f);
		hold(ObstacleGround(outdoor, wall), bank, north(), 2.f);
		hold(ObstacleGround(outdoor, wall), bank, north(true), 2.f);
		CHECK(bank.z == doctest::Approx(30.f + 3.7f + RADIUS).epsilon(0.001));
	}
	SUBCASE(
		"plan order-castle: the gate's passage is free, the wall stops the party, the hall's step leads to its door"
	) {
		const std::vector<Obstacle> gate = placedRow(*tables, "order_gate", 32.f, 30.f);
		Body through = standing(ObstacleGround(outdoor, gate), 32.f, 38.f);
		hold(ObstacleGround(outdoor, gate), through, north(), 4.f);
		CHECK(through.z < 25.f);
		const std::vector<Obstacle> wall = placedRow(*tables, "order_wall", 32.f, 30.f);
		Body outside = standing(ObstacleGround(outdoor, wall), 32.f, 34.f);
		hold(ObstacleGround(outdoor, wall), outside, north(true), 2.f);
		CHECK(outside.z == doctest::Approx(30.f + 0.95f + RADIUS).epsilon(0.001));
		const std::vector<Obstacle> hall = placedRow(*tables, "order_convent", 32.f, 30.f);
		Body door = standing(ObstacleGround(outdoor, hall), 32.f, 40.f);
		hold(ObstacleGround(outdoor, hall), door, north(), 3.f);
		CHECK(door.z == doctest::Approx(30.f + 6.2f + RADIUS).epsilon(0.001));
		CHECK(door.feet == doctest::Approx(0.12f));
	}
	SUBCASE("plan guild-houses: the party reaches each guild's door, a guild's front (its first box) stops it") {
		const std::pair<const char*, float> fronts[] = {
			{"guild_water", 2.75f},
			{"guild_earth", 3.9f},
			{"guild_body", 2.65f},
			{"guild_spirit", 3.75f},
			{"guild_mind", 5.25f}
		};
		for (const auto& [id, front] : fronts) {
			CAPTURE(id);
			const std::vector<Obstacle> house = placedRow(*tables, id, 32.f, 30.f);
			const ObstacleGround ground(outdoor, house);
			Body body = standing(ground, 32.f, 41.f);
			hold(ground, body, north(), 4.f);
			CHECK(body.z == doctest::Approx(30.f + front + RADIUS).epsilon(0.001));
			CHECK(body.feet == doctest::Approx(0.f));
		}
	}
	SUBCASE("the way through the gate is free") {
		const std::vector<Obstacle> gate = placedRow(*tables, "palisade_gate", 32.f, 30.f);
		const ObstacleGround ground(outdoor, gate);
		Body body = standing(ground, 32.f, 36.f);
		hold(ground, body, north(), 3.f);
		CHECK(body.z < 26.f);
		CHECK(body.x == doctest::Approx(32.f));
	}
}

// plan classic-mouse-mode: a right-click on decor finds its box along the view's ray.
TEST_CASE("collision: a ray enters a placed box where it meets it, else misses") {
	const Obstacle crate{{1.f, 0.5f, 0.f, 0.f, 2.f}, 10.f, 0.f, 10.f, 0.f};
	// From 5 m south at eye height, looking north (-z): it meets the south face, 0.5 m before the middle.
	const std::optional<float> hit = crate.rayHit(10.f, 1.6f, 15.f, 0.f, 0.f, -1.f);
	REQUIRE(hit);
	CHECK(*hit == doctest::Approx(4.5f));
	CHECK_FALSE(crate.rayHit(10.f, 1.6f, 15.f, 0.f, 0.f, 1.f)); // looking away
	CHECK_FALSE(crate.rayHit(12.f, 1.6f, 15.f, 0.f, 0.f, -1.f)); // beside it
	CHECK_FALSE(crate.rayHit(10.f, 2.5f, 15.f, 0.f, 0.f, -1.f)); // over its top
	// Turned 90 degrees its narrow side faces south: a ray 0.8 m to the side meets it unturned only.
	const Obstacle turned{{1.f, 0.5f, 0.f, 0.f, 2.f}, 10.f, 0.f, 10.f, 90.f};
	CHECK(crate.rayHit(10.8f, 1.6f, 15.f, 0.f, 0.f, -1.f));
	CHECK_FALSE(turned.rayHit(10.8f, 1.6f, 15.f, 0.f, 0.f, -1.f));
	const std::optional<float> narrow = turned.rayHit(10.3f, 1.6f, 15.f, 0.f, 0.f, -1.f);
	REQUIRE(narrow);
	CHECK(*narrow == doctest::Approx(4.f));
	// Looking down onto it from above.
	const std::optional<float> down = crate.rayHit(10.f, 5.f, 10.f, 0.f, -1.f, 0.f);
	REQUIRE(down);
	CHECK(*down == doctest::Approx(3.f));
}
