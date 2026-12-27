// The towns' props (plan town-props): what floats stands on the water; Kernavė's stalls, signs and boats on the shipped
// map.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/region.h"
#include "../../src/model/model_info.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr float BOAT_HALF = 2.6f; // a log boat's half length
constexpr float DRAFT = 0.2f; // what it needs under the water's surface

struct Shipped {
	Tables tables;
	Region region;
};

const Shipped& kernave() {
	static const Shipped shipped = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
		REQUIRE(region);
		return Shipped{std::move(*tables), std::move(*region)};
	}();
	return shipped;
}

float apart(float ax, float az, float bx, float bz) { return std::hypot(ax - bx, az - bz); }
} // namespace

TEST_CASE("town-props: decor.tsv's floats is yes or empty") {
	MapErrors errors("decor.tsv");
	const std::string head = "id\tname\tmodel\tfloats\n";
	const std::vector<DecorRow> rows = parseDecor(head + "boat\tBoat\tboat\tyes\nfence\tFence\tfence\t\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].floats);
	CHECK_FALSE(rows[1].floats);
	MapErrors bad("decor.tsv");
	parseDecor(head + "boat\tBoat\tboat\tno\n", bad);
	CHECK_FALSE(bad.empty());
}

TEST_CASE("windmill-sails: decor.tsv's speed is frames a second or empty") {
	MapErrors errors("decor.tsv");
	const std::string head = "id\tname\tmodel\tspeed\n";
	const std::vector<DecorRow> rows = parseDecor(head + "sails\tMill\tsails\t6.7\nfence\tFence\tfence\t\n", errors);
	REQUIRE(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].speed == doctest::Approx(6.7f));
	CHECK(rows[1].speed == 0.f);
	for (const char* wrong : {"fast", "0", "-3", "1000"}) {
		CAPTURE(wrong);
		MapErrors bad("decor.tsv");
		parseDecor(head + "sails\tMill\tsails\t" + wrong + "\n", bad);
		CHECK_FALSE(bad.empty());
	}
}

TEST_CASE("windmill-sails: a speed in frames a second plays that many") {
	AnimPlayback p;
	AdvancePlayback(p, 12, true, SpeedOf(6.7f)); // sets the step alone when no step is due
	CHECK(p.step * 1000.f / static_cast<float>(FRAME_STEP_PERIOD_MS) == doctest::Approx(6.7f));
}

TEST_CASE("town-props: a boat lies on the water, on dry land on the ground; a post stands on the bed") {
	Region region;
	region.width = region.depth = 2;
	region.heights = {-1.5f, -1.5f, -1.5f, -1.5f};
	region.surfaces.assign(4, SurfaceKind::Sand);
	region.text.water = 0.25f;
	DecorRow boat, post;
	boat.floats = true;
	CHECK(decorHeight(region, boat, 1.f, 1.f) == doctest::Approx(0.25f));
	CHECK(decorHeight(region, post, 1.f, 1.f) == doctest::Approx(-1.5f));
	region.heights.assign(4, 2.f);
	CHECK(decorHeight(region, boat, 1.f, 1.f) == doctest::Approx(2.f));
	region.text.water.reset(); // a map without water
	region.heights.assign(4, -3.f);
	CHECK(decorHeight(region, boat, 1.f, 1.f) == doctest::Approx(-3.f));
}

TEST_CASE("town-props: every trade, inn and house of worship in Kernavė has its sign by the door") {
	constexpr std::array<std::pair<const char*, const char*>, 10> SIGNS{{
		{"town_inn", "sign_mug"},
		{"town_market", "sign_boot"},
		{"town_smithy", "sign_anvil"},
		{"magic_shop", "sign_star"},
		{"fur_trader", "sign_pelt"},
		{"germanic_merchant", "sign_scales"},
		{"drill_hall", "sign_sword"},
		{"kernave_stable", "sign_horseshoe"},
		{"town_temple", "sign_flame"},
		{"town_church", "sign_cross"},
	}};
	const RegionText& text = kernave().region.text;
	for (const auto& [screen, sign] : SIGNS) {
		CAPTURE(screen);
		const auto door = std::ranges::find(text.doors, screen, &RegionDoor::screen);
		REQUIRE(door != text.doors.end());
		const auto post = std::ranges::find(text.decor, sign, &PlacedDecor::id);
		REQUIRE(post != text.decor.end());
		CHECK(apart(door->x, door->z, post->x, post->z) < 6.f);
		CHECK(apart(door->x, door->z, post->x, post->z) > 1.3f); // not in the way in
	}
}

TEST_CASE("town-props: five stalls ring Kernavė's square, off the walkers' paths; the boats have water under them") {
	const Region& region = kernave().region;
	int stalls = 0, boats = 0;
	for (const PlacedDecor& d : region.text.decor) {
		if (d.id.starts_with("market_stall")) {
			stalls++;
			CHECK(apart(d.x, d.z, 310.f, 310.f) == doctest::Approx(12.f).epsilon(0.1));
			for (const PlacedWalker& w : region.text.walkers) {
				CHECK(apart(d.x, d.z, w.x, w.z) > 2.f);
				for (const auto& [x, z] : w.path)
					CHECK(apart(d.x, d.z, x, z) > 2.f);
			}
		}
		if (d.id != "boat")
			continue;
		boats++;
		const float yaw = d.yawDeg * 3.14159265f / 180.f;
		for (const float along : {-BOAT_HALF, 0.f, BOAT_HALF})
			CHECK(region.heightAt(d.x + std::sin(yaw) * along, d.z + std::cos(yaw) * along) < -DRAFT);
	}
	CHECK(stalls == 5);
	CHECK(boats == 2);
}
