// Ritterburg's quarters on the shipped map (plan ritterburg-quarters): a Germanic town inside the wall, a door at every
// house, a sign by every trade, and the party's body gets to every door and into every fenced yard.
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

struct Town {
	Tables tables;
	Region region;
	std::vector<Obstacle> blocks; // the decor too high to step onto
};

const Town& town() {
	static const Town t = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "ritterburg"), *tables, errors);
		REQUIRE(region);
		std::vector<Obstacle> blocks;
		for (const PlacedDecor& d : region->text.decor)
			for (const CollisionBox& box : tables->decorRow(d.id)->box.boxes)
				if (box.height > 0.5f)
					blocks.push_back(Obstacle{box, d.x, region->heightAt(d.x, d.z), d.z, d.yawDeg, true, true});
		return Town{std::move(*tables), std::move(*region), std::move(blocks)};
	}();
	return t;
}

float apart(float ax, float az, float bx, float bz) { return std::hypot(ax - bx, az - bz); }
bool inTheWall(float x, float z) { return x > 228.f && x < 352.f && z > 196.f && z < 304.f; }
bool isHouse(const std::string& id) {
	return id.starts_with("timber_frame") || id.starts_with("merchant_house") || id.starts_with("log_house");
}

bool freeAt(float x, float z) {
	return std::ranges::none_of(town().blocks, [x, z](const Obstacle& o) {
		return std::abs(o.x - x) < 15.f && std::abs(o.z - z) < 15.f && o.pushCircle(x, z, BodyTuning::RADIUS);
	});
}

// Where the body walks to from the main street, inside the wall, on a grid of STEP metres.
constexpr float STEP = 0.25f;
constexpr int SIDE = 500;
constexpr float WEST = 228.f, NORTH = 188.f;
struct Reach {
	std::vector<char> seen = std::vector<char>(static_cast<size_t>(SIDE) * SIDE, 0);
	[[nodiscard]] bool near(float x, float z, float within) const {
		const int r = static_cast<int>(within / STEP) + 1;
		const int ci = static_cast<int>((x - WEST) / STEP), cj = static_cast<int>((z - NORTH) / STEP);
		for (int j = std::max(0, cj - r); j <= std::min(SIDE - 1, cj + r); j++)
			for (int i = std::max(0, ci - r); i <= std::min(SIDE - 1, ci + r); i++)
				if (seen[(static_cast<size_t>(j) * SIDE) + static_cast<size_t>(i)] != 0 &&
					apart(WEST + static_cast<float>(i) * STEP, NORTH + static_cast<float>(j) * STEP, x, z) <= within)
					return true;
		return false;
	}
};

Reach walkEverywhere() {
	Reach r;
	std::vector<std::array<int, 2>> todo{
		{static_cast<int>((290.f - WEST) / STEP), static_cast<int>((270.f - NORTH) / STEP)}
	};
	while (!todo.empty()) {
		const auto [i, j] = todo.back();
		todo.pop_back();
		for (const auto& [di, dj] : {std::array{1, 0}, std::array{-1, 0}, std::array{0, 1}, std::array{0, -1}}) {
			const int ni = i + di, nj = j + dj;
			if (ni < 0 || nj < 0 || ni >= SIDE || nj >= SIDE)
				continue;
			char& known = r.seen[(static_cast<size_t>(nj) * SIDE) + static_cast<size_t>(ni)];
			const float x = WEST + static_cast<float>(ni) * STEP, z = NORTH + static_cast<float>(nj) * STEP;
			if (known != 0 || !inTheWall(x, z) || !freeAt(x, z))
				continue;
			known = 1;
			todo.push_back({ni, nj});
		}
	}
	return r;
}

} // namespace

TEST_CASE("ritterburg-quarters: no Balt's building inside the wall, a door at every house") {
	int houses = 0;
	for (const PlacedDecor& d : town().region.text.decor) {
		CAPTURE(d.id);
		CAPTURE(d.x);
		CAPTURE(d.z);
		if (inTheWall(d.x, d.z))
			for (const char* baltic : // whatever its look (plan house-looks)
				 {"log_house", "log_house_small", "log_house_shingle", "stable", "barn", "granary", "fence"})
				CHECK(town().tables.decorRow(d.id)->model != baltic);
		if (!isHouse(d.id))
			continue;
		houses++;
		CHECK(std::ranges::any_of(town().region.text.doors, [&d](const RegionDoor& door) {
			return apart(door.x, door.z, d.x, d.z) < 4.f;
		}));
	}
	CHECK(houses >= 40);
}

TEST_CASE("ritterburg-quarters: every trade has its sign by the door, not in the way in") {
	constexpr std::array<std::pair<const char*, const char*>, 6> SIGNS{{
		{"armoury", "sign_helm"},
		{"scriptorium", "sign_book"},
		{"merchant_store", "sign_scales"},
		{"crossed_keys", "sign_keys"},
		{"brick_church", "sign_cross"},
		{"ritterburg_stable", "sign_horseshoe"},
	}};
	const RegionText& text = town().region.text;
	for (const auto& [screen, sign] : SIGNS) {
		CAPTURE(std::string(screen));
		const auto door = std::ranges::find(text.doors, screen, &RegionDoor::screen);
		REQUIRE(door != text.doors.end());
		const auto post = std::ranges::find(text.decor, sign, &PlacedDecor::id);
		REQUIRE(post != text.decor.end());
		CHECK(apart(door->x, door->z, post->x, post->z) < 6.f);
		CHECK(apart(door->x, door->z, post->x, post->z) > 1.3f);
	}
}

TEST_CASE("ritterburg-quarters: on foot to every door and into every yard; the walkers' ways are free") {
	const Reach reach = walkEverywhere();
	for (const RegionDoor& door : town().region.text.doors) {
		if (!inTheWall(door.x, door.z))
			continue;
		CAPTURE(door.screen);
		CAPTURE(door.x);
		CAPTURE(door.z);
		CHECK(reach.near(door.x, door.z, 1.2f));
	}
	constexpr std::array<std::pair<const char*, PlanPoint>, 18> YARDS{{
		{"the corner by the north-west tower", {233.f, 202.f}},
		{"the tanners' yard", {235.f, 232.f}},
		{"the garden with the linden", {232.f, 266.f}},
		{"the corner by the south-west tower", {233.f, 298.f}},
		{"north-west garden", {256.f, 210.f}},
		{"behind the main street's houses", {270.f, 211.f}},
		{"behind the armoury", {262.f, 226.f}},
		{"the merchants' back yard", {258.f, 250.f}},
		{"the garden north of the cottage", {262.f, 279.f}},
		{"the garden with the hens", {262.f, 294.f}},
		{"the garden by the tithe yard", {307.f, 206.f}},
		{"the tithe yard", {335.f, 206.f}},
		{"the brothers' herb garden", {324.f, 228.f}},
		{"the smith's yard", {347.f, 238.f}},
		{"the widow's garden", {341.f, 276.f}},
		{"the mason's garden", {313.f, 298.f}},
		{"the weaver's garden", {327.f, 298.f}},
		{"the brothers' lindens", {342.f, 292.f}},
	}};
	for (const auto& [name, at] : YARDS) {
		CAPTURE(std::string(name));
		CHECK(reach.near(at.x, at.z, 0.5f));
	}
	for (const PlacedWalker& w : town().region.text.walkers) {
		CAPTURE(w.id);
		PlanPoint from{w.x, w.z};
		std::vector<PlanPoint> way{from};
		for (const auto& [x, z] : w.path)
			way.push_back({x, z});
		for (const PlanPoint& to : way) {
			for (int k = 0; k <= 40; k++) {
				const float part = static_cast<float>(k) / 40.f;
				CAPTURE(from.x + ((to.x - from.x) * part));
				CAPTURE(from.z + ((to.z - from.z) * part));
				CHECK(freeAt(from.x + ((to.x - from.x) * part), from.z + ((to.z - from.z) * part)));
			}
			from = to;
		}
	}
}

TEST_CASE("ritterburg-quarters: the coach's horse stands between its shafts") {
	const RegionText& text = town().region.text;
	const auto coach = std::ranges::find(text.decor, "coach", &PlacedDecor::id);
	REQUIRE(coach != text.decor.end());
	const auto horse = std::ranges::find(text.monsters, "horse_harnessed_dark", &PlacedMonster::id);
	REQUIRE(horse != text.monsters.end());
	CHECK(apart(coach->x, coach->z, horse->x, horse->z) == doctest::Approx(3.15f).epsilon(0.01));
	CHECK(std::abs(std::remainder(coach->yawDeg + 180.f - horse->yaw.value_or(0.f), 360.f)) < 0.1f);
}
