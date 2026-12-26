// Monsters indoors (plan bat-cave): the `monster` line of indoor.map and its checks, the walk grid over the sectors'
// floors, sight blocked by the rock between rooms, a bat that finds its way round a corner (walls stop it) under the
// ceiling and bites, the map checker's monster out of reach.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/collision.h"
#include "../../src/world/map_check.h"
#include "../../src/world/monsters.h"
#include "../../src/world/tables.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/decor_row.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr float TICK = 1.f / 60.f;

// Room A (0..8 square) and room B (10..18 x 14..22), an L of corridors between them: east from A, then south into B.
// The rock between the rooms hides one from the other.
const std::string ROOMS = "indoor rooms\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 4 0 4\n"
						  "sector a floor 0 ceil 3 poly 0,0 8,0 8,2 8,4 8,8 0,8\n"
						  "sector east floor 0 ceil 3 poly 8,2 14,2 14,4 12,4 8,4\n"
						  "sector south floor 0 ceil 3 poly 12,4 14,4 14,14 12,14\n"
						  "sector b floor 0 ceil 3 poly 10,14 12,14 14,14 18,14 18,22 10,22\n";

Tables tables() {
	Tables t;
	t.textures.push_back({"floor_slabs", "indoor/floor_slabs", SurfaceKind::Road, 1});
	t.textures.push_back({"ceiling_rough", "indoor/ceiling_rough", SurfaceKind::Rock, 2});
	t.textures.push_back({"wall_stone", "indoor/wall_stone", SurfaceKind::Rock, 3});
	MonsterRow bat;
	bat.id = bat.name = bat.family = "bat";
	bat.hp = 8;
	bat.attack = 5;
	bat.damage = {1, 4, 0};
	bat.speed = 5.f;
	bat.temper = Temper::Hostile;
	bat.nerve = Nerve::Reckless;
	bat.sight = 20.f;
	bat.reach = 1.3f;
	bat.size = 1.2f;
	bat.flies = true;
	bat.wander = 0.f;
	t.monsters.push_back(bat);
	return t;
}

IndoorMap rooms(const std::string& more, MapErrors& errors) {
	IndoorMap map = parseIndoorText(ROOMS + more, errors);
	checkIndoor(map, tables(), errors);
	return map;
}

PartySpot partyAt(float x, float z) { return {x, 0.f, z, BodyTuning::EYE_HEIGHT}; }

bool inRoom(const IndoorMap& map, const Monster& m) { return map.sectorHolding(m.x, m.y, m.z) >= 0; }

} // namespace

TEST_CASE("bat-cave: an indoor monster line, its count and radius; an unknown id or a place in the rock is an error") {
	MapErrors errors("m");
	const IndoorMap map = rooms("monster bat 4 1 4 count 3 radius 2\n", errors);
	CHECK(errors.empty());
	REQUIRE(map.monsters.size() == 1);
	CHECK(map.monsters[0].id == "bat");
	CHECK(map.monsters[0].y == doctest::Approx(1.f));
	CHECK(map.monsters[0].count == 3);
	CHECK(map.monsters[0].radius == doctest::Approx(2.f));

	MapErrors bad("m");
	rooms("monster wolf 4 0 4\nmonster bat 4 0 12\nmonster bat 4 0 4 count 0\n", bad);
	REQUIRE(bad.all().size() == 3);
	CHECK(bad.all()[0].find("count must be 1 or more") != std::string::npos);
	CHECK(bad.all()[1].find("unknown monster 'wolf'") != std::string::npos);
	CHECK(bad.all()[2].find("monster bat at 4,12 height 0 is in no sector") != std::string::npos);
}

TEST_CASE("bat-cave: the indoor walk grid opens the rooms' floors, not the rock, and finds the way round the corner") {
	MapErrors errors("m");
	const IndoorMap map = rooms("", errors);
	REQUIRE(errors.empty());
	const WalkGrid grid(map, {});
	CHECK(grid.walkable(4.f, 4.f));
	CHECK(grid.walkable(13.f, 10.f));
	CHECK_FALSE(grid.walkable(4.f, 12.f)); // rock
	CHECK_FALSE(grid.straight(4.f, 4.f, 14.f, 18.f)); // through the rock
	const std::vector<PlanPoint> way = grid.path(4.f, 4.f, 14.f, 18.f);
	REQUIRE_FALSE(way.empty());
	for (const PlanPoint& p : way)
		CHECK(map.sectorHolding(p.x, 0.5f, p.z) >= 0);
}

TEST_CASE("bat-cave: the rock between two rooms hides the party; in the bat's room it is seen") {
	MapErrors errors("m");
	const IndoorMap map = rooms("monster bat 4 0 4\n", errors);
	REQUIRE(errors.empty());
	const MonsterGround world(map);
	const Monsters monsters(world, tables(), {}, 1);
	REQUIRE(monsters.all.size() == 1);
	CHECK_FALSE(monsters.sees(world, 0, 14.f, BodyTuning::EYE_HEIGHT, 18.f));
	CHECK(monsters.sees(world, 0, 6.f, BodyTuning::EYE_HEIGHT, 6.f));
	const PartySpot party = partyAt(14.f, 18.f);
	CHECK(monsters.nearestInView(world, party, yawToward(14.f, 18.f, 4.f, 4.f), 35.f, 30.f) == -1);
}

TEST_CASE("bat-cave: a bat flies under the ceiling, chases round the corner inside the rooms and bites") {
	MapErrors errors("m");
	const IndoorMap map = rooms("monster bat 13 0 8\n", errors);
	REQUIRE(errors.empty());
	const MonsterGround world(map);
	Monsters monsters(world, tables(), {}, 1);
	REQUIRE(monsters.all.size() == 1);
	Monster& bat = monsters.all[0];
	bat.recovery = 1.f;
	CHECK(bat.y + 1.2f <= 3.f + 0.01f); // placed under the 3 m ceiling
	const IndoorGround ground(map);
	const ObstacleGround on(ground, {});
	Rng rng(9);
	// The party in room A's corner, out of the bat's sight (it is in the south corridor): a blow brings it on.
	const PartySpot party = partyAt(2.f, 6.f);
	CHECK_FALSE(monsters.sees(world, 0, party.x, party.eye, party.z));
	monsters.hit(world, 0, 0);
	int bites = 0;
	bool insideAll = true;
	for (float t = 0.f; t < 12.f; t += TICK) {
		for (const MonsterEvent& e : monsters.update(world, on, party, TICK, rng))
			bites += e.kind == MonsterEvent::Kind::Bite ? 1 : 0;
		insideAll = insideAll && inRoom(map, bat) && bat.y + 1.2f <= 3.f + 0.01f;
		if (bites > 0)
			break;
	}
	CHECK(insideAll);
	CHECK(bites > 0);
}

TEST_CASE("bat-cave: the map checker finds an indoor monster out of reach") {
	MapErrors errors("m");
	CheckedMap map;
	map.dir = "maps/rooms";
	map.indoor = rooms(
		"sector shut floor 0 ceil 3 poly 20,0 24,0 24,4 20,4\nmonster bat 22 0 2\nmonster bat 4 0 4\n",
		errors
	);
	REQUIRE(errors.empty());
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	REQUIRE(r.errors.size() == 1);
	CHECK(r.errors[0].find("rooms/indoor.map:9: monster bat at 22,2 is out of reach") != std::string::npos);
}

TEST_CASE("bat-cave: the shipped cave loads, its exit leads to Pagirys, its six bats placed in its rooms") {
	std::vector<std::string> errors;
	const std::optional<Tables> shipped = loadTables(TABLES_DIR, errors);
	REQUIRE(shipped.has_value());
	const std::optional<IndoorMap> cave = loadIndoor(Paths::findDir(CONTENT_DIR "maps", "bat-cave"), *shipped, errors);
	REQUIRE(cave.has_value());
	CHECK(errors.empty());
	REQUIRE(cave->doors.size() == 1);
	CHECK(cave->doors[0].exit);
	CHECK(cave->doors[0].map == "pagirys");
	CHECK(std::ranges::contains(cave->decor, "cellar_door", &PlacedDecor::id)); // plan cave-doors: the way out shows
	const MonsterGround world(*cave);
	const Monsters monsters(world, *shipped, {}, 1);
	CHECK(monsters.all.size() == 6);
	for (const Monster& m : monsters.all)
		CHECK(cave->sectorHolding(m.x, m.y, m.z) >= 0);
}
