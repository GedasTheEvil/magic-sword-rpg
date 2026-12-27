// Ritterburg, the Order's town (plan order-town), on the shipped maps: the way there and back, the streets open from
// gate to gate, the castle above the town, the coach's days.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/links.h"
#include "../../src/world/region.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Towns {
	Tables tables;
	Region kernave, ritterburg;
};

Towns towns() {
	std::vector<std::string> errors;
	std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	std::optional<Region> town = loadRegion(Paths::findDir(CONTENT_DIR "maps", "ritterburg"), *tables, errors);
	CHECK(errors.empty());
	REQUIRE(kernave);
	REQUIRE(town);
	return {std::move(*tables), std::move(*kernave), std::move(*town)};
}

} // namespace

TEST_CASE("order-town: Ritterburg lies seven days north of Kernavė, road to road") {
	const Towns t = towns();
	CHECK(t.ritterburg.text.header.title.value == "Ritterburg");
	CHECK(t.ritterburg.text.header.faction.value == "germanic");
	const std::optional<Trip> north = tripOver(t.kernave, Side::North, 300.f, 0.3f, 0.f);
	REQUIRE(north);
	CHECK(north->map == "ritterburg");
	CHECK(north->days == 7);
	std::string error;
	CHECK(arrivalIn(t.ritterburg, *north, error));
	CHECK(t.kernave.surfaceAt(301.f, 3.f) == SurfaceKind::Road);
	CHECK(t.ritterburg.surfaceAt(301.f, 509.f) == SurfaceKind::Road);
	const std::optional<Trip> south = tripOver(t.ritterburg, Side::South, 300.f, 511.7f, 180.f);
	REQUIRE(south);
	CHECK(south->map == "kernave");
	CHECK(south->days == 7);
	CHECK(arrivalIn(t.kernave, *south, error));
	CHECK(error.empty());
	// The ford over the Šventupė on the way: waded.
	for (float z = 135.f; z < 170.f; z += 1.f)
		CHECK(t.kernave.heightAt(350.f, z) > -BodyTuning::WADE_DEPTH);
	// The castle stands over the town.
	CHECK(t.ritterburg.heightAt(290.f, 150.f) > t.ritterburg.heightAt(290.f, 250.f) + 6.f);
}

TEST_CASE("order-town: straight walks through the gates and streets, nothing in the way") {
	const Towns t = towns();
	std::vector<Obstacle> decor;
	for (const PlacedDecor& d : t.ritterburg.text.decor)
		for (const CollisionBox& box : t.tables.decorRow(d.id)->box.boxes)
			decor.push_back(Obstacle{box, d.x, t.ritterburg.heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	const OutdoorGround outdoor(t.ritterburg);
	const ObstacleGround ground(outdoor, decor);
	struct Way {
		std::string name;
		float x, z, toX, toZ;
	};
	const Way ways[] = {
		{"south gate, square, north gate, castle gate, the commander's hall", 290.f, 330.f, 290.f, 146.f},
		{"the square to the east gate and out", 306.f, 257.5f, 362.f, 258.f},
		{"the lane under the west wall", 244.f, 201.f, 244.f, 290.f},
		{"the square to the church's door", 300.f, 243.f, 311.f, 243.f},
	};
	for (const Way& w : ways) {
		CAPTURE(w.name);
		std::optional<Body> body = placeBody(ground, w.x, w.z, t.ritterburg.heightAt(w.x, w.z));
		REQUIRE(body);
		MoveInput in;
		in.forward = 1.f;
		in.yawDeg = std::atan2(w.x - w.toX, w.z - w.toZ) * 180.f / std::numbers::pi_v<float>;
		for (int k = 0; k < 60 * 80 && std::hypot(body->x - w.toX, body->z - w.toZ) > 0.5f; k++)
			moveBody(ground, *body, in, 1.f / 60.f);
		CHECK(std::hypot(body->x - w.toX, body->z - w.toZ) <= 0.5f);
	}
}
