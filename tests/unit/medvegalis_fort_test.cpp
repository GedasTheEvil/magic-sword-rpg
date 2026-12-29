// Medvėgalis' closed bailey, its warriors, doors and gardens on the shipped map (plan medvegalis-fort-life).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/body.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
struct Town {
	Tables tables;
	Region region;
};

const Town& medvegalis() {
	static const Town town = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "medvegalis"), *tables, errors);
		REQUIRE(region);
		return Town{std::move(*tables), std::move(*region)};
	}();
	return town;
}

float apart(float ax, float az, float bx, float bz) { return std::hypot(ax - bx, az - bz); }

constexpr PlanPoint BAILEY{234.f, 238.f}; // its middle
constexpr float BAILEY_REACH = 32.f; // metres from it: past the wall on every side
constexpr float STEP = 0.5f;
constexpr int SIDE = 1024; // the region, in steps

// How the party's body gets out of the bailey on foot (no slope steeper than it climbs, round `walls`); none: shut in.
std::optional<PlanPoint> wayOut(const Region& region, const std::vector<Obstacle>& walls) {
	std::vector<char> seen(static_cast<size_t>(SIDE) * SIDE, 0);
	const auto free = [&walls](PlanPoint p) {
		return std::ranges::none_of(walls, [p](const Obstacle& o) {
			return std::abs(o.x - p.x) < 8.f && std::abs(o.z - p.z) < 8.f && o.pushCircle(p.x, p.z, BodyTuning::RADIUS);
		});
	};
	const auto steep = [&region](PlanPoint p) {
		const float alongX = region.heightAt(p.x + STEP, p.z) - region.heightAt(p.x - STEP, p.z);
		const float alongZ = region.heightAt(p.x, p.z + STEP) - region.heightAt(p.x, p.z - STEP);
		return std::hypot(alongX, alongZ) > BodyTuning::maxGradient() * 2.f * STEP;
	};
	std::vector<std::array<int, 2>> todo{{static_cast<int>(BAILEY.x / STEP), static_cast<int>(BAILEY.z / STEP)}};
	while (!todo.empty()) {
		const auto [i, j] = todo.back();
		todo.pop_back();
		const PlanPoint here{static_cast<float>(i) * STEP, static_cast<float>(j) * STEP};
		if (apart(here.x, here.z, BAILEY.x, BAILEY.z) > BAILEY_REACH)
			return here;
		for (const auto& [di, dj] : {std::array{1, 0}, std::array{-1, 0}, std::array{0, 1}, std::array{0, -1}}) {
			const int ni = i + di, nj = j + dj;
			char& known = seen[(static_cast<size_t>(nj) * SIDE) + static_cast<size_t>(ni)];
			const PlanPoint next{static_cast<float>(ni) * STEP, static_cast<float>(nj) * STEP};
			if (known || steep(next) || !free(next))
				continue;
			known = 1;
			todo.push_back({ni, nj});
		}
	}
	return std::nullopt;
}
} // namespace

TEST_CASE("medvegalis-fort-life: with its two gates shut nobody leaves the bailey, each gate alone lets him out") {
	const Region& region = medvegalis().region;
	std::vector<Obstacle> walls, gates;
	for (const PlacedDecor& d : region.text.decor) {
		if (!d.id.starts_with("palisade") || apart(d.x, d.z, BAILEY.x, BAILEY.z) > BAILEY_REACH)
			continue;
		const float y = region.heightAt(d.x, d.z);
		for (const CollisionBox& box : medvegalis().tables.decorRow(d.id)->box.boxes)
			walls.push_back(Obstacle{box, d.x, y, d.z, d.yawDeg, true, true});
		if (d.id == "palisade_gate")
			gates.push_back(Obstacle{CollisionBox{3.6f, 1.f, 0.f, 0.f, 4.f}, d.x, y, d.z, d.yawDeg, true, true});
	}
	REQUIRE(gates.size() == 2);
	std::vector<Obstacle> shut = walls;
	shut.insert(shut.end(), gates.begin(), gates.end());
	const std::optional<PlanPoint> gap = wayOut(region, shut);
	CAPTURE(gap.value_or(PlanPoint{0.f, 0.f}).x);
	CAPTURE(gap.value_or(PlanPoint{0.f, 0.f}).z);
	CHECK(!gap);
	for (const Obstacle& gate : gates) {
		CAPTURE(gate.x);
		std::vector<Obstacle> one = walls;
		one.push_back(gate);
		CHECK(wayOut(region, one).has_value());
	}
}

TEST_CASE("medvegalis-fort-life: seven warriors, one at least by every gate and by the hall, who fight as guards") {
	const Town& town = medvegalis();
	int warriors = 0;
	for (const PlacedWalker& w : town.region.text.walkers) {
		const NpcRow* row = town.tables.npc(w.id);
		REQUIRE(row);
		if (row->role != "a warrior")
			continue;
		warriors++;
		CAPTURE(w.id);
		CHECK(row->fights == "baltic_guard");
		CHECK(row->talk == (w.id == "sirvydas" ? "sirvydas" : "fort_guards")); // his own: plan fort-buildings
	}
	CHECK(warriors == 7);
	const auto guarded = [&town](float x, float z, float reach) {
		return std::ranges::any_of(town.region.text.walkers, [&](const PlacedWalker& w) {
			return town.tables.npc(w.id)->role == "a warrior" && apart(w.x, w.z, x, z) < reach;
		});
	};
	for (const PlacedDecor& d : town.region.text.decor)
		if (d.id == "palisade_gate" || d.id == "castle_gate" || d.id == "chief_hall")
			CHECK(guarded(d.x, d.z, 9.f));
}

TEST_CASE("medvegalis-fort-life: every house has its door, and nobody and nothing stands in the way of one") {
	const RegionText& text = medvegalis().region.text;
	int houses = 0;
	for (const PlacedDecor& d : text.decor) {
		if (!d.id.starts_with("log_house"))
			continue;
		houses++;
		CAPTURE(d.x);
		CAPTURE(d.z);
		CHECK(std::ranges::any_of(text.doors, [&d](const RegionDoor& door) {
			return apart(door.x, door.z, d.x, d.z) < 3.2f;
		}));
	}
	CHECK(houses == 23);
	for (const RegionDoor& door : text.doors) {
		CAPTURE(door.screen);
		for (const PlacedWalker& w : text.walkers) {
			CAPTURE(w.id);
			CHECK(apart(door.x, door.z, w.x, w.z) > 4.f);
		}
		for (const PlacedDecor& d : text.decor) {
			CAPTURE(d.id);
			if (d.id == "fence" || d.id.starts_with("sign_") || d.id == "coach" || d.id == "amber_table")
				CHECK(apart(door.x, door.z, d.x, d.z) > 1.8f);
		}
	}
}

TEST_CASE("medvegalis-fort-life: the smithy, the tavern, the trader and the stable have their sign by the door") {
	constexpr std::array<std::pair<const char*, const char*>, 4> SIGNS{{
		{"hill_smithy", "sign_anvil"},
		{"hill_tavern", "sign_mug"},
		{"trader_house", "sign_scales"},
		{"medvegalis_stable", "sign_horseshoe"},
	}};
	const RegionText& text = medvegalis().region.text;
	for (const auto& [screen, sign] : SIGNS) {
		CAPTURE(screen);
		const auto door = std::ranges::find(text.doors, screen, &RegionDoor::screen);
		REQUIRE(door != text.doors.end());
		const auto post = std::ranges::find(text.decor, sign, &PlacedDecor::id);
		REQUIRE(post != text.decor.end());
		CHECK(apart(door->x, door->z, post->x, post->z) < 7.f);
	}
}
