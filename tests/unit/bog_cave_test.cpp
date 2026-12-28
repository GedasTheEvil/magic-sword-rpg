// The bog cave (plan bog-cave): an indoor map's standing water (`water HEIGHT`: read, never too deep to wade, the
// dead's and the ghost's, the tread, the minimap), the shipped cave, and that a `kill bog-cave` goal (the Fighter's
// promotion, plan promotion-quests) is met once its dead are dead.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quests.h"
#include "../../src/world/indoor.h"
#include "../../src/world/links.h"
#include "../../src/world/minimap.h"
#include "../../src/world/monsters.h"
#include "../../src/world/movement.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/monster_row.h"
#include "../../src/rules/quest_row.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> read = loadTables(TABLES_DIR, errors);
		REQUIRE(read.has_value());
		return *std::move(read);
	}();
	return t;
}

// A dry room (floor 0) west of a wet one (floor -1), with this water line.
IndoorMap rooms(const std::string& water, MapErrors& errors) {
	IndoorMap map = parseIndoorText(
		"indoor rooms\ntextures bog_floor bog_ceiling bog_wall\nentrance in 2 0 2\n" + water +
			"sector dry floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nsector wet floor -1 ceil 3 poly 4,0 8,0 8,4 4,4\n",
		errors
	);
	checkIndoor(map, tables(), errors);
	return map;
}

IndoorMap cave() {
	std::vector<std::string> errors;
	std::optional<IndoorMap> map = loadIndoor(Paths::findDir(CONTENT_DIR "maps", "bog-cave"), tables(), errors);
	CHECK(errors.empty());
	REQUIRE(map.has_value());
	return *std::move(map);
}

} // namespace

TEST_CASE("bog-cave: an indoor map's water line, once, never deeper than the party wades") {
	MapErrors good("m");
	CHECK(rooms("water -0.2\n", good).water == doctest::Approx(-0.2f));
	CHECK(good.empty());
	MapErrors none("m");
	CHECK_FALSE(rooms("", none).water.has_value());
	CHECK(none.empty());
	MapErrors deep("m");
	rooms("water 0.3\n", deep);
	REQUIRE(deep.all().size() == 1);
	CHECK(deep.all()[0] == "m:6: sector wet is 1.3 m under water at 4,0: too deep to wade");
	MapErrors twice("m");
	rooms("water 0\nwater -0.5\n", twice);
	CHECK(twice.all().size() == 1);
}

TEST_CASE("bog-cave: the water indoors: over the floor, the ghost above it, the tread, the minimap") {
	MapErrors errors("m");
	const IndoorMap map = rooms("water -0.2\n", errors);
	REQUIRE(errors.empty());
	const MonsterGround world(map);
	CHECK(world.waterOver(-1.f) == doctest::Approx(0.8f));
	CHECK(world.waterOver(0.f) == 0.f);
	CHECK(world.underWater(-0.5f));
	CHECK_FALSE(world.underWater(0.1f));

	Body body;
	body.x = 6.f;
	body.z = 2.f;
	body.feet = -1.f;
	body.sector = 1;
	CHECK(treadIndoors(map, tables(), body).water);
	body.x = 2.f;
	body.feet = 0.f;
	body.sector = 0;
	CHECK_FALSE(treadIndoors(map, tables(), body).water);

	const std::vector<MapTone> tones = minimapTones(map, tables(), {4.f, 2.f, 8.f, 8}, 0.f);
	CHECK(tones[3 * 8 + 1] == MapTone::Dirt);
	CHECK(tones[3 * 8 + 6] == MapTone::Water);
}

TEST_CASE("bog-cave: the shipped cave: its way out and Pagirys' door lead to each other, only the bog's dead in it") {
	const IndoorMap map = cave();
	REQUIRE(map.doors.size() == 1);
	CHECK(map.doors[0].exit);
	CHECK(map.doors[0].map == "pagirys");
	CHECK(map.header.wake.value == "pagirys"); // from the region
	std::vector<std::string> errors;
	const std::optional<Region> pagirys = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), tables(), errors);
	REQUIRE(pagirys.has_value());
	const auto door = std::ranges::find(pagirys->text.doors, "bog-cave", &RegionDoor::map);
	REQUIRE(door != pagirys->text.doors.end());
	CHECK(map.entrance(door->entrance) != nullptr);

	const MonsterGround world(map);
	const Monsters monsters(world, tables(), {}, 1);
	std::map<std::string, int> count;
	for (const Monster& m : monsters.all) {
		count[m.row->id]++;
		CHECK(m.row->family == "drowned");
		CHECK(map.sectorHolding(m.x, m.y, m.z) >= 0);
	}
	CHECK(count["drowned"] == 9);
	CHECK(count["drowned_walker"] == 4);
	CHECK(count["drowned_ghost"] == 3);
	// The last chamber is where they are thickest, the ghosts leading them.
	CHECK(std::ranges::count_if(monsters.all, [](const Monster& m) { return m.z > 41.f; }) == 7);
	CHECK(std::ranges::count_if(monsters.all, [](const Monster& m) {
			  return m.z > 41.f && m.row->id == "drowned_ghost";
		  }) == 2);
}

TEST_CASE("bog-cave: a `kill bog-cave` goal is met once every one of its dead is dead, given or not") {
	std::vector<std::string> errors;
	std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
	REQUIRE(party.has_value());
	QuestRow quest = *party->quest("bat_cave"); // its goal alone changed: the quest itself is plan promotion-quests'
	quest.id = "bravery";
	quest.goal.map = "bog-cave";
	party->quests = {quest};
	std::vector<std::string> found;
	checkQuests(*party, tables(), "tables", CONTENT_DIR "maps", found);
	CHECK(found.empty()); // the map is found by the goal's name

	const IndoorMap map = cave();
	Monsters monsters(MonsterGround(map), tables(), {}, 1);
	const auto cleared = [&](const std::vector<std::string>& ids, const std::string& /*keys*/) {
		CHECK(ids.empty()); // any monster of the map
		return std::ranges::none_of(monsters.all, &Monster::alive);
	};
	Party heroes;
	for (int i = 0; i + 1 < static_cast<int>(monsters.all.size()); i++)
		monsters.kill(i);
	CHECK(markKills(*party, heroes, "bog-cave", cleared).empty()); // one still walks
	monsters.kill(static_cast<int>(monsters.all.size()) - 1);
	CHECK(markKills(*party, heroes, "bog-cave", cleared).size() == 1);
	CHECK(questStep(heroes, quest) == QuestStep::Offer); // before it is given; it stays met
}
