// The forest's game (plan forest-wildlife): the shipped rows, their places, the herd that runs together, the wander at
// a walk's pace, the one item a corpse carries.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/loot.h"
#include "../../src/world/collision.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr float TICK = 1.f / 60.f;

const Tables& tables() {
	static const std::optional<Tables> loaded = [] {
		std::vector<std::string> errors;
		return loadTables(CONTENT_DIR "tables/", errors);
	}();
	REQUIRE(loaded);
	return *loaded;
}

const MonsterRow& rowOf(std::string_view id) {
	const MonsterRow* row = tables().monster(id);
	REQUIRE(row != nullptr);
	return *row;
}

// A flat 128 x 128 m meadow with these shipped animals.
struct Meadow {
	Region region;
	OutdoorGround ground{region};
	Monsters monsters;

	std::vector<Obstacle> trunks;

	explicit Meadow(std::vector<PlacedMonster> placed, std::vector<Obstacle> wood = {}) : trunks(std::move(wood)) {
		region.width = region.depth = 64;
		region.heights.assign(64 * 64, 0.f);
		region.surfaces.assign(64 * 64, SurfaceKind::Grass);
		region.text.monsters = std::move(placed);
		monsters = Monsters(MonsterGround(region), tables(), trunks, 1);
	}
	void run(float x, float z, float seconds) {
		Rng rng(9);
		const ObstacleGround on(ground, trunks);
		for (float t = 0.f; t < seconds; t += TICK)
			monsters.update(MonsterGround(region), on, {x, 0.f, z, BodyTuning::EYE_HEIGHT}, TICK, rng);
	}
	[[nodiscard]] MonsterState state(int i) const { return monsters.all[static_cast<size_t>(i)].state; }
};

// A stag, a hind 10 m behind it, one 40 m off, a cow by its side.
std::vector<PlacedMonster> herd() {
	return {
		{.id = "stag", .x = 60.f, .z = 60.f, .wander = 0.f},
		{.id = "deer", .x = 60.f, .z = 50.f, .wander = 0.f},
		{.id = "deer", .x = 60.f, .z = 20.f, .wander = 0.f},
		{.id = "cow", .x = 63.f, .z = 60.f, .wander = 0.f}
	};
}

} // namespace

TEST_CASE("forest-wildlife: the rows: timid game that sees farther than it shies, faster than the wolves") {
	for (const char* id : {"deer", "stag", "fox"}) {
		CAPTURE(id);
		const MonsterRow& row = rowOf(id);
		CHECK(row.temper == Temper::Timid);
		CHECK(row.animal);
		CHECK(row.sight > row.shy);
		CHECK(row.speed > rowOf("wolf").speed);
		CHECK(row.walk > 0.f);
		CHECK(row.walk < row.speed * MonsterTuning::WANDER_PACE);
	}
}

TEST_CASE("forest-wildlife: one of the herd that shies from the party takes those near along, no other animal") {
	Meadow m(herd());
	m.run(60.f, 69.f, 0.1f); // 9 m from the stag, 19 from the hind (she shies at 14)
	CHECK(m.state(0) == MonsterState::Flee);
	CHECK(m.state(1) == MonsterState::Flee);
	CHECK(m.state(2) == MonsterState::Idle);
	CHECK(m.state(3) == MonsterState::Idle);
	m.run(60.f, 69.f, 6.f);
	CHECK(m.monsters.all[0].z < 45.f);
	CHECK(m.monsters.all[1].z < 42.f);
}

TEST_CASE("forest-wildlife: at a gallop through a thick wood they do not stick at the trunks") {
	std::vector<Obstacle> wood;
	for (int i = 0; i < 20; i++) // a trunk of 0.8 m every 5 m, no straight lane between them
		for (int j = 0; j < 20; j++)
			wood.push_back(
				{CollisionBox{0.4f, 0.4f, 0.f, 0.f, 8.f},
				 12.f + 5.f * static_cast<float>(i) + static_cast<float>((j * 7) % 5),
				 0.f,
				 12.f + 5.f * static_cast<float>(j) + static_cast<float>((i * 3) % 4),
				 0.f}
			);
	for (const float x : {50.f, 56.3f, 61.f, 67.7f, 72.f}) {
		CAPTURE(x);
		Meadow m(
			{{.id = "deer", .x = x, .z = 95.f, .wander = 0.f}, {.id = "stag", .x = x + 3.f, .z = 96.f, .wander = 0.f}},
			wood
		);
		const float x0 = m.monsters.all[0].x, z0 = m.monsters.all[0].z;
		m.run(x0, z0 + 8.f, 0.5f);
		REQUIRE(m.state(0) == MonsterState::Flee);
		m.run(x0, z0 + 8.f, 4.5f);
		for (const Monster& one : m.monsters.all) // 30 m in the open; round the trunks most of it
			CHECK(std::hypot(one.x - x0, one.z - z0 - 8.f) > 24.f);
	}
}

TEST_CASE("forest-wildlife: the stag struck comes with its antlers, its hinds run; below half its health it runs too") {
	Meadow m(herd());
	const MonsterGround world(m.region);
	m.monsters.hit(world, 0, 10);
	CHECK(m.state(0) == MonsterState::Chase);
	CHECK(m.state(1) == MonsterState::Flee);
	m.monsters.hit(world, 0, 20);
	CHECK(m.state(0) == MonsterState::Flee);
}

TEST_CASE("forest-wildlife: calm it wanders at its row's walk, not at a share of its gallop") {
	Meadow m({{.id = "deer", .x = 60.f, .z = 60.f, .wander = 10.f}});
	const Monster& deer = m.monsters.all[0];
	float fastest = 0.f;
	for (int k = 0; k < 60 * 30; k++) {
		const float x = deer.x, z = deer.z;
		m.run(120.f, 120.f, TICK * 0.5f);
		fastest = std::max(fastest, std::hypot(deer.x - x, deer.z - z) / TICK);
	}
	CHECK(fastest > 0.8f * deer.row->walk);
	CHECK(fastest < 1.1f * deer.row->walk);
}

TEST_CASE("forest-wildlife: a fox carries its fur now and then, a deer nothing") {
	Rng rng(5);
	int furs = 0;
	for (int k = 0; k < 1000; k++) {
		const std::string item = rollLoot(tables(), rowOf("fox"), rng);
		CHECK((item.empty() || item == "fox_fur"));
		furs += item.empty() ? 0 : 1;
		CHECK(rollLoot(tables(), rowOf("deer"), rng).empty());
	}
	CHECK(furs > 330);
	CHECK(furs < 470);
}

TEST_CASE("forest-wildlife: every region has a herd and a fox, all clear of the wolves, one herd in the sacred grove") {
	for (const char* name : {"pagirys", "kernave", "ritterburg", "belozersk", "medvegalis", "vilkakalnis"}) {
		CAPTURE(name);
		std::vector<std::string> errors;
		const std::optional<Region> region = loadRegion(
			std::string(CONTENT_DIR "maps/regions/") + name,
			tables(),
			errors
		);
		REQUIRE(region);
		const std::vector<PlacedMonster>& all = region->text.monsters;
		const auto count = [&](const char* id) { return std::ranges::count(all, id, &PlacedMonster::id); };
		CHECK(count("stag") >= 1);
		CHECK(count("deer") >= 1);
		CHECK(count("fox") >= 1);
		for (const PlacedMonster& game : all)
			if (game.id == "stag" || game.id == "fox")
				for (const PlacedMonster& wolf : all)
					if (rowOf(wolf.id).family == "wolf") {
						CAPTURE(game.x);
						CHECK(std::hypot(game.x - wolf.x, game.z - wolf.z) > 50.f);
					}
		if (std::string(name) == "medvegalis")
			CHECK(std::ranges::count_if(all, [&](const PlacedMonster& m) {
					  return m.id == "deer" && sacredForestAt(region->text, m.x, m.z) != nullptr;
				  }) == 1);
	}
}
