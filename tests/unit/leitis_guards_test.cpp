// The duke's castle guards on the shipped map (plan leitis-guards).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/walkers.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

TEST_CASE(
	"leitis-guards: two stand before the castle gate, one walks the palisade, one the yard, and back without getting "
	"stuck"
) {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	REQUIRE(region);
	std::erase_if(region->text.walkers, [&tables](const PlacedWalker& w) {
		return tables->npc(w.id)->fights != "leitis_guard";
	});
	REQUIRE(region->text.walkers.size() == 4);
	std::vector<Obstacle> decor;
	for (const PlacedDecor& d : region->text.decor)
		for (const CollisionBox& box : tables->decorRow(d.id)->box.boxes)
			decor.push_back(Obstacle{box, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	Walkers walkers(*region, *tables, decor, 7);
	const OutdoorGround ground(*region);
	const ObstacleGround on(ground, decor);
	const PartySpot party{400.f, 0.f, 400.f, 1.7f};
	std::vector<bool> reachedEnd(4, false), cameBack(4, false);
	for (float t = 0.f; t < 300.f; t += 0.05f) {
		walkers.update(*region, on, party, 0.05f);
		for (size_t i = 0; i < 4; i++) {
			const Walker& w = walkers.all[i];
			const PlacedWalker& p = region->text.walkers[i];
			if (p.path.empty()) {
				CHECK(std::hypot(w.x - p.x, w.z - p.z) < 0.5f);
				CHECK(std::abs(std::remainder(w.yawDeg - 225.f, 360.f)) < 1.f); // down the ramp
				continue;
			}
			const auto [endX, endZ] = p.path.back();
			reachedEnd[i] = reachedEnd[i] || std::hypot(w.x - endX, w.z - endZ) < 1.f;
			cameBack[i] = cameBack[i] || (reachedEnd[i] && std::hypot(w.x - p.x, w.z - p.z) < 1.f);
		}
	}
	for (size_t i = 0; i < 4; i++) {
		CAPTURE(region->text.walkers[i].id);
		CHECK(cameBack[i] == !region->text.walkers[i].path.empty());
	}
}

TEST_CASE("leitis-guards: a Leitis is far above the party's first fights") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	const MonsterRow *leitis = tables->monster("leitis_guard"), *hunter = tables->monster("baltic_guard");
	REQUIRE(leitis != nullptr);
	REQUIRE(hunter != nullptr);
	CHECK(leitis->hp > 2 * hunter->hp);
	CHECK(leitis->armour > hunter->armour);
	CHECK(leitis->attack > hunter->attack);
}
