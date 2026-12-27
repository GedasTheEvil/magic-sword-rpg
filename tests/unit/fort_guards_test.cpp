// The hill fort's guards on the shipped map (plan fort-guards).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/walkers.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

TEST_CASE("fort-guards: Skomantas walks from the fort to the village well and back without getting stuck") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
	REQUIRE(region);
	std::erase_if(region->text.walkers, [](const PlacedWalker& w) { return w.id != "skomantas"; });
	REQUIRE(region->text.walkers.size() == 1);
	std::vector<Obstacle> decor;
	for (const PlacedDecor& d : region->text.decor)
		for (const CollisionBox& box : tables->decorRow(d.id)->box.boxes)
			decor.push_back(Obstacle{box, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	Walkers walkers(*region, *tables, decor, 7);
	const OutdoorGround ground(*region);
	const ObstacleGround on(ground, decor);
	const PartySpot party{400.f, 0.f, 400.f, 1.7f};
	const Walker& w = walkers.all[0];
	const auto near = [&w](float x, float z) { return std::hypot(w.x - x, w.z - z) < 1.f; };
	float atWell = 0.f, back = 0.f;
	for (float t = 0.f; t < 900.f && back == 0.f; t += 0.05f) {
		walkers.update(*region, on, party, 0.05f);
		if (atWell == 0.f && near(226.f, 280.f))
			atWell = t;
		if (atWell > 0.f && near(112.f, 112.f))
			back = t;
	}
	MESSAGE("at the well after " << atWell << " s, back after " << back << " s");
	CHECK(atWell > 0.f);
	CHECK(back > atWell);
}
