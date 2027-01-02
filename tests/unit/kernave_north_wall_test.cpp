// Kernavė's palisade and gates on the shipped map (plan kernave-north-wall).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/body.h"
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
#include <vector>

namespace {
struct Town {
	Tables tables;
	Region region;
	std::vector<Obstacle> walls; // the palisade's boxes, its gates' too
};

Town town() {
	std::vector<std::string> errors;
	std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	REQUIRE(region);
	std::vector<Obstacle> walls;
	for (const PlacedDecor& d : region->text.decor) {
		if (!d.id.starts_with("palisade"))
			continue;
		for (const CollisionBox& box : tables->decorRow(d.id)->box.boxes)
			walls.push_back(Obstacle{box, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
	}
	return {std::move(*tables), std::move(*region), std::move(walls)};
}

// The way out of the town for the party's body: from the square over every half metre it can walk to (no slope steeper
// than it climbs, round the palisade), till one lies past the wall (none: shut in). A jump down from the duke's
// ramp is not looked at: it leads out, never in.
constexpr float STEP = 0.5f;
constexpr int SIDE = 1024; // the region, in steps
std::optional<PlanPoint> wayOut(const Region& region, const std::vector<Obstacle>& walls) {
	std::vector<char> seen(static_cast<size_t>(SIDE) * SIDE, 0);
	const auto free = [&](PlanPoint p) {
		return std::ranges::none_of(walls, [p](const Obstacle& o) {
			return std::abs(o.x - p.x) < 8.f && std::abs(o.z - p.z) < 8.f && o.pushCircle(p.x, p.z, BodyTuning::RADIUS);
		});
	};
	const auto steep = [&region](PlanPoint p) {
		const float alongX = region.heightAt(p.x + STEP, p.z) - region.heightAt(p.x - STEP, p.z);
		const float alongZ = region.heightAt(p.x, p.z + STEP) - region.heightAt(p.x, p.z - STEP);
		return std::hypot(alongX, alongZ) > BodyTuning::maxGradient() * 2.f * STEP;
	};
	std::vector<std::array<int, 2>> todo{{620, 640}};
	while (!todo.empty()) {
		const auto [i, j] = todo.back();
		todo.pop_back();
		const PlanPoint here{static_cast<float>(i) * STEP, static_cast<float>(j) * STEP};
		if (std::hypot(here.x - 310.f, here.z - 310.f) > 90.f && (here.x > 262.f || here.z > 270.f))
			return here;
		for (const auto& [di, dj] : {std::array{1, 0}, std::array{-1, 0}, std::array{0, 1}, std::array{0, -1}}) {
			const int ni = i + di, nj = j + dj;
			if (ni < 0 || nj < 0 || ni >= SIDE || nj >= SIDE)
				continue;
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

TEST_CASE("kernave-north-wall: with its four gates shut nobody leaves the town, each gate alone lets him out") {
	const Town t = town();
	std::vector<Obstacle> gates;
	for (const PlacedDecor& d : t.region.text.decor)
		if (d.id == "palisade_gate")
			gates.push_back(
				Obstacle{
					CollisionBox{2.f, 1.f, 0.f, 0.f, 4.f},
					d.x,
					t.region.heightAt(d.x, d.z),
					d.z,
					d.yawDeg,
					true,
					true
				}
			);
	REQUIRE(gates.size() == 4);
	std::vector<Obstacle> shut = t.walls;
	shut.insert(shut.end(), gates.begin(), gates.end());
	const std::optional<PlanPoint> gap = wayOut(t.region, shut);
	CAPTURE(gap.value_or(PlanPoint{0.f, 0.f}).x);
	CAPTURE(gap.value_or(PlanPoint{0.f, 0.f}).z);
	CHECK(!gap);
	for (size_t open = 0; open < gates.size(); open++) {
		CAPTURE(open);
		std::vector<Obstacle> one = t.walls;
		for (size_t i = 0; i < gates.size(); i++)
			if (i != open)
				one.push_back(gates[i]);
		CHECK(wayOut(t.region, one).has_value());
	}
}

TEST_CASE("kernave-north-wall: every gate has its guard, every house its door") {
	const Town t = town();
	const auto near = [](float ax, float az, float bx, float bz, float reach) {
		return std::hypot(ax - bx, az - bz) < reach;
	};
	int houses = 0;
	for (const PlacedDecor& d : t.region.text.decor) {
		CAPTURE(d.id);
		CAPTURE(d.x);
		CAPTURE(d.z);
		if (d.id == "palisade_gate")
			CHECK(std::ranges::any_of(t.region.text.walkers, [&](const PlacedWalker& w) {
				return t.tables.npc(w.id)->role == "a gate guard" && near(w.x, w.z, d.x, d.z, 9.f);
			}));
		if (d.id.starts_with("log_house") || d.id.starts_with("timber_frame_house") || d.id.starts_with("izba") ||
			d.id == "duke_house") {
			houses++;
			CHECK(std::ranges::any_of(t.region.text.doors, [&](const auto& door) {
				return near(door.x, door.z, d.x, d.z, 4.5f);
			}));
		}
	}
	CHECK(houses >= 25);
}
