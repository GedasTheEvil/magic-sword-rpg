// Laumkiemis' yard on the shipped map (plan laumkiemis-yard): roads that arrive, kitchen gardens with one way in and no
// fence alone, boats on water, the stable's horses, and the first steps of a new game as free as before.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/body.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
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

struct Village {
	Tables tables;
	Region region;
	std::vector<Obstacle> blocks; // the decor too high to step onto
};

const Village& village() {
	static const Village v = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
		REQUIRE(region);
		std::vector<Obstacle> blocks;
		for (const PlacedDecor& d : region->text.decor) {
			std::vector<CollisionBox> boxes = tables->decorRow(d.id)->box.boxes;
			if (d.id == "fence") // its box comes from the model
				boxes = {CollisionBox{.halfX = 1.f, .halfZ = 0.1f, .height = 1.f}};
			for (const CollisionBox& box : boxes)
				if (box.height > 0.5f)
					blocks.push_back(Obstacle{box, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
		}
		return Village{std::move(*tables), std::move(*region), std::move(blocks)};
	}();
	return v;
}

float apart(float ax, float az, float bx, float bz) { return std::hypot(ax - bx, az - bz); }

bool freeAt(float x, float z) {
	return std::ranges::none_of(village().blocks, [x, z](const Obstacle& o) {
		return std::abs(o.x - x) < 15.f && std::abs(o.z - z) < 15.f && o.pushCircle(x, z, BodyTuning::RADIUS);
	});
}

bool freeWay(PlanPoint from, PlanPoint to) {
	const int steps = static_cast<int>(apart(from.x, from.z, to.x, to.z) / 0.25f) + 1;
	for (int k = 0; k <= steps; k++) {
		const float part = static_cast<float>(k) / static_cast<float>(steps);
		if (!freeAt(from.x + ((to.x - from.x) * part), from.z + ((to.z - from.z) * part)))
			return false;
	}
	return true;
}

// The five gardens: 8 x 6 m round their middles.
struct Garden {
	PlanPoint middle;
	float yawDeg = 0;
};
constexpr std::array<Garden, 5> GARDENS{{
	{{240.6f, 246.6f}, 342.f},
	{{200.3f, 266.8f}, 63.f},
	{{210.6f, 310.9f}, 146.f},
	{{251.3f, 307.5f}, 220.f},
	{{262.8f, 292.4f}, 252.f},
}};

// How many ways lead through a garden's fence: runs of free points along its outline.
int waysIn(const Garden& g) {
	constexpr float HALF_X = 4.f, HALF_Z = 3.f, STEP = 0.1f;
	const float s = std::sin(g.yawDeg * 0.017453293f), c = std::cos(g.yawDeg * 0.017453293f);
	std::vector<bool> open;
	const auto along = [&](PlanPoint from, PlanPoint to) {
		const int steps = static_cast<int>(apart(from.x, from.z, to.x, to.z) / STEP);
		for (int k = 0; k < steps; k++) {
			const float part = static_cast<float>(k) / static_cast<float>(steps);
			const float x = from.x + ((to.x - from.x) * part), z = from.z + ((to.z - from.z) * part);
			open.push_back(freeAt(g.middle.x + (x * c) + (z * s), g.middle.z - (x * s) + (z * c)));
		}
	};
	along({-HALF_X, -HALF_Z}, {HALF_X, -HALF_Z});
	along({HALF_X, -HALF_Z}, {HALF_X, HALF_Z});
	along({HALF_X, HALF_Z}, {-HALF_X, HALF_Z});
	along({-HALF_X, HALF_Z}, {-HALF_X, -HALF_Z});
	int runs = 0;
	for (size_t i = 0; i < open.size(); i++)
		runs += open[i] && !open[(i + open.size() - 1) % open.size()] ? 1 : 0;
	return runs;
}

// Whether the body gets from the road to a point, on a grid of 0.25 m over the village.
bool reachedFromTheRoad(PlanPoint to) {
	constexpr int SIDE = 480;
	constexpr float WEST = 170.f, NORTH = 230.f, STEP = 0.25f;
	static const std::vector<char> seen = [] {
		std::vector<char> known(static_cast<size_t>(SIDE) * SIDE, 0);
		std::vector<std::array<int, 2>> todo{{240, 344}}; // 230,316
		while (!todo.empty()) {
			const auto [i, j] = todo.back();
			todo.pop_back();
			for (const auto& [di, dj] : {std::array{1, 0}, std::array{-1, 0}, std::array{0, 1}, std::array{0, -1}}) {
				const int ni = i + di, nj = j + dj;
				if (ni < 0 || nj < 0 || ni >= SIDE || nj >= SIDE)
					continue;
				char& cell = known[(static_cast<size_t>(nj) * SIDE) + static_cast<size_t>(ni)];
				if (cell != 0 ||
					!freeAt(WEST + (static_cast<float>(ni) * STEP), NORTH + (static_cast<float>(nj) * STEP)))
					continue;
				cell = 1;
				todo.push_back({ni, nj});
			}
		}
		return known;
	}();
	const auto i = static_cast<size_t>((to.x - WEST) / STEP), j = static_cast<size_t>((to.z - NORTH) / STEP);
	return seen[(j * SIDE) + i] != 0;
}

} // namespace

TEST_CASE("laumkiemis-yard: every garden has one way in, no fence stands alone") {
	for (const Garden& g : GARDENS) {
		CAPTURE(g.middle.x);
		CAPTURE(g.middle.z);
		CHECK(waysIn(g) == 1);
		CHECK(reachedFromTheRoad(g.middle));
	}
	const std::vector<PlacedDecor>& decor = village().region.text.decor;
	for (const PlacedDecor& d : decor) {
		if (!d.id.contains("fence") || apart(d.x, d.z, 230.f, 280.f) > 60.f)
			continue;
		CAPTURE(d.x);
		CAPTURE(d.z);
		CHECK(std::ranges::count_if(decor, [&d](const PlacedDecor& o) {
				  return o.id.contains("fence") && apart(o.x, o.z, d.x, d.z) < 4.6f;
			  }) >= 2); // itself and a neighbour
	}
}

TEST_CASE("laumkiemis-yard: the roads arrive: at the pier, in the yard, at the stable's door") {
	const Region& r = village().region;
	constexpr std::array<std::array<PlanPoint, 2>, 6> ROADS{{
		{{{230.f, 316.f}, {230.f, 343.f}}},
		{{{228.5f, 348.f}, {224.f, 352.5f}}},
		{{{216.f, 355.5f}, {209.f, 358.8f}}},
		{{{205.f, 247.f}, {208.f, 254.f}}},
		{{{208.f, 254.f}, {212.f, 262.f}}},
		{{{232.f, 320.5f}, {237.f, 320.5f}}},
	}};
	for (const auto& [from, to] : ROADS) {
		CAPTURE(from.x);
		CAPTURE(from.z);
		CHECK(freeWay(from, to));
		for (int k = 0; k <= 8; k++) {
			const float part = static_cast<float>(k) / 8.f;
			CHECK(
				r.surfaceAt(from.x + ((to.x - from.x) * part), from.z + ((to.z - from.z) * part)) ==
				r.surfaceAt(230.f, 316.f)
			);
		}
	}
}

TEST_CASE("laumkiemis-yard: the boats float, the coach's horse stands between its shafts") {
	const Region& r = village().region;
	int boats = 0;
	for (const PlacedDecor& d : r.text.decor) {
		if (d.id != "boat")
			continue;
		CHECK(r.heightAt(d.x, d.z) < -0.25f); // the family's too (plan family-easter-egg)
		if (apart(d.x, d.z, 139.f, 427.f) < 15.f)
			continue; // on the far shore, not the pier's
		boats++;
		CHECK(apart(d.x, d.z, 205.9f, 360.89f) < 12.f);
	}
	CHECK(boats == 2);
	const auto coach = std::ranges::find(r.text.decor, "coach", &PlacedDecor::id);
	REQUIRE(coach != r.text.decor.end());
	const auto horse = std::ranges::find(r.text.monsters, "horse_harnessed_dun", &PlacedMonster::id);
	REQUIRE(horse != r.text.monsters.end());
	CHECK(apart(coach->x, coach->z, horse->x, horse->z) == doctest::Approx(3.15f).epsilon(0.01));
	CHECK(std::abs(std::remainder(coach->yawDeg + 180.f - horse->yaw.value_or(0.f), 360.f)) < 0.1f);
}

TEST_CASE("laumkiemis-yard: a new game's way up the road, the doors and the walkers' ways are free") {
	CHECK(freeWay({230.f, 316.f}, {230.f, 285.f}));
	const RegionText& text = village().region.text;
	for (const RegionDoor& door : text.doors) {
		if (apart(door.x, door.z, 230.f, 280.f) > 60.f)
			continue;
		CAPTURE(door.x);
		CAPTURE(door.z);
		bool reached = false;
		for (int k = 0; k < 24; k++) {
			const float a = static_cast<float>(k) * 0.2618f;
			reached |= freeAt(door.x + (std::sin(a) * 1.2f), door.z + (std::cos(a) * 1.2f));
		}
		CHECK(reached);
	}
	for (const PlacedWalker& w : text.walkers) {
		CAPTURE(w.id);
		PlanPoint from{w.x, w.z};
		CHECK(freeAt(from.x, from.z));
		for (const auto& [x, z] : w.path) {
			CHECK(freeWay(from, {x, z}));
			from = {x, z};
		}
	}
}
