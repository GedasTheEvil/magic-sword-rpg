// Belozersk's life (plan belozersk-town-life) on the shipped map: the fences close, every izba has its door, the
// prince's guards, the boats on the water.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/region.h"
#include "../../src/world/talk.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {
struct Shipped {
	Tables tables;
	Region region;
};

const Shipped& belozersk() {
	static const Shipped shipped = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "belozersk"), *tables, errors);
		REQUIRE(region);
		return Shipped{std::move(*tables), std::move(*region)};
	}();
	return shipped;
}

bool isFence(const PlacedDecor& d) { return d.id.starts_with("board_fence") || d.id.starts_with("rail_fence"); }

// (x, z) of the decor's own frame on the map.
PlanPoint onMap(const PlacedDecor& d, float x, float z) {
	const float yaw = d.yawDeg * std::numbers::pi_v<float> / 180.f;
	return {d.x + (x * std::cos(yaw)) + (z * std::sin(yaw)), d.z - (x * std::sin(yaw)) + (z * std::cos(yaw))};
}

struct Wall {
	const PlacedDecor* of;
	Obstacle box;
};
} // namespace

TEST_CASE("belozersk-town-life: each fence ends at another or a house, or leaves a gap a cart gets through") {
	const Shipped& town = belozersk();
	std::vector<Wall> walls;
	for (const PlacedDecor& d : town.region.text.decor) {
		if (!isFence(d) && !d.id.starts_with("izba"))
			continue;
		for (const CollisionBox& box : town.tables.decorRow(d.id)->box.boxes)
			walls.push_back({&d, Obstacle{box, d.x, 0.f, d.z, d.yawDeg, true, true}});
	}
	const auto hit = [&walls](const PlacedDecor& self, PlanPoint p, float reach) {
		return std::ranges::any_of(walls, [&](const Wall& w) {
			return w.of != &self && std::abs(w.box.x - p.x) < 9.f && std::abs(w.box.z - p.z) < 9.f &&
				   w.box.pushCircle(p.x, p.z, reach);
		});
	};
	int fences = 0, gaps = 0;
	for (const PlacedDecor& d : town.region.text.decor) {
		if (!isFence(d))
			continue;
		fences++;
		const float half = town.tables.decorRow(d.id)->box.boxes.front().halfX;
		for (const float side : {-1.f, 1.f}) {
			if (hit(d, onMap(d, side * half, 0.f), 0.3f))
				continue;
			CAPTURE(d.id);
			CAPTURE(d.x);
			CAPTURE(d.z);
			CAPTURE(side);
			gaps++;
			float wide = 0.3f; // the way on along the fence, to what stands there
			while (wide < 8.f && !hit(d, onMap(d, side * (half + wide), 0.f), 0.05f))
				wide += 0.05f;
			CHECK(wide > 2.8f); // a cart is 1.9 m wide
			CHECK(wide < 5.2f);
		}
	}
	CHECK(fences > 150);
	CHECK(gaps >= 18);
}

TEST_CASE("belozersk-town-life: every izba has a door, the houses are of several kinds") {
	const Shipped& town = belozersk();
	int houses = 0, plain = 0;
	for (const PlacedDecor& d : town.region.text.decor) {
		if (!d.id.starts_with("izba"))
			continue;
		CAPTURE(d.x);
		CAPTURE(d.z);
		houses++;
		plain += d.id == "izba" ? 1 : 0; // the blue one, new (plan house-looks)
		const PlanPoint front = onMap(d, 0.f, 4.15f);
		CHECK(std::ranges::any_of(town.region.text.doors, [&](const RegionDoor& door) {
			return std::hypot(door.x - front.x, door.z - front.z) < 0.2f;
		}));
	}
	CHECK(houses == 28);
	CHECK(plain * 2 <= houses + 2);
	CHECK(std::ranges::none_of(town.region.text.decor, [](const PlacedDecor& d) {
		return d.id.starts_with("granary") || d.id == "stable" || d.id == "stable_new"; // the Balts' kinds
	}));
}

TEST_CASE("belozersk-town-life: the prince's guards stand at the gate and in the yard, and fight as the druzhina") {
	const Shipped& town = belozersk();
	const MonsterRow *guard = town.tables.monster("slav_guard"), *order = town.tables.monster("order_guard");
	REQUIRE(guard);
	CHECK(guard->hp == order->hp);
	int atGate = 0, inYard = 0;
	for (const PlacedWalker& w : town.region.text.walkers) {
		const NpcRow* row = town.tables.npc(w.id);
		REQUIRE(row);
		if (row->fights != "slav_guard")
			continue;
		CHECK(row->talk == "druzhina");
		CHECK(row->speaks == std::vector<std::string>{"slavic"});
		const bool out = w.z > 212.5f;
		(out ? atGate : inYard)++;
		if (out)
			CHECK(std::abs(w.x - 303.f) > 2.7f); // the way through the gate stays free
	}
	CHECK(atGate == 2);
	CHECK(inYard == 1);
}

TEST_CASE("belozersk-town-life: the boats lie on the water at a pier, every pier reaches it") {
	const Shipped& town = belozersk();
	const Region& region = town.region;
	int boats = 0;
	for (const PlacedDecor& d : region.text.decor) {
		CAPTURE(d.x);
		CAPTURE(d.z);
		if (d.id == "pier") {
			const PlanPoint end = onMap(d, 0.f, 8.f);
			CHECK(region.heightAt(end.x, end.z) < region.text.water.value_or(0.f) - 0.3f);
		}
		if (d.id != "boat" && d.id != "river_boat")
			continue;
		boats++;
		const float half = d.id == "boat" ? 2.4f : 4.f;
		for (const float along : {-half, 0.f, half}) {
			const PlanPoint p = onMap(d, 0.f, along);
			CHECK(region.heightAt(p.x, p.z) < region.text.water.value_or(0.f) - 0.1f);
		}
		CHECK(std::ranges::any_of(region.text.decor, [&](const PlacedDecor& pier) {
			return pier.id == "pier" && std::hypot(pier.x - d.x, pier.z - d.z) < 11.f;
		}));
	}
	CHECK(boats == 4);
}

TEST_CASE("belozersk-town-life: the new horses come after the monsters an old save knows") {
	const auto& monsters = belozersk().region.text.monsters;
	const auto bear = std::ranges::find(monsters, "bear_old", &PlacedMonster::id);
	REQUIRE(bear != monsters.end());
	CHECK(std::none_of(monsters.begin(), bear, [](const PlacedMonster& m) { return m.id.starts_with("horse"); }));
	REQUIRE(monsters.end() - bear >= 6); // the forest's game after them (plan forest-wildlife)
	CHECK(std::all_of(bear + 1, bear + 6, [](const PlacedMonster& m) { return m.id.starts_with("horse"); }));
}
