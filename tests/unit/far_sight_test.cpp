// Far Sight's dots on the minimap (plan far-sight-dot-colours; src/rules/far_sight.h): which monster is red, green or
// yellow, and what each rank adds, each at its own rank and the one below.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/far_sight.h"
#include "../../src/world/indoor.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

Monster monster(bool hostile, MonsterState state = MonsterState::Idle) {
	Monster m;
	m.x = 3.f;
	m.z = 4.f;
	m.hostile = hostile;
	m.state = state;
	return m;
}

// A door between two rooms, secret, and a plate trap in the first.
IndoorMap rooms() {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(
		"indoor rooms\ntextures hearth_floor hearth_ceiling hearth_wall\nentrance in 1 0 1\n"
		"sector room floor 0 ceil 3 poly 0,0 4,0 4,2 4,3.6 4,8 0,8 0,6 1,6 2,6 2,5 1,5 0,5\n"
		"sector plate floor 0 ceil 3 poly 1,5 2,5 2,6 1,6\n"
		"sector strip floor 0 ceil 3 poly 0,5 1,5 1,6 0,6\n"
		"sector door floor 0 ceil 2.1 poly 4,2 4.6,2 4.6,3.6 4,3.6\n"
		"sector cell floor 0 ceil 2.5 poly 4.6,0 9,0 9,5 4.6,5 4.6,3.6 4.6,2\n"
		"mover door ceil 0 2.1 speed 1 trigger use secret 6\ntrap stones plate stones 6\n",
		errors
	);
	checkIndoor(map, tables(), errors);
	REQUIRE(errors.empty());
	return map;
}

PlacedChest chest(const std::string& id, const std::string& trap = {}) {
	PlacedChest c;
	c.id = id;
	c.x = 7.f;
	c.z = 1.f;
	c.trap = trap;
	c.trapDifficulty = 4;
	return c;
}

size_t trapDots(const ChestState& chests, const TrapState& traps, Rank rank) {
	FarSightDots dots;
	addChestAndTrapDots(dots, chests, traps, rank);
	return dots.traps.size();
}

} // namespace

TEST_CASE("far-sight-dot-colours: hostile is an enemy, calm a friend") {
	CHECK(monsterDot(monster(true), false) == MonsterDot::Enemy);
	CHECK(monsterDot(monster(false), false) == MonsterDot::Friend);
}

TEST_CASE("far-sight-dot-colours: an animal fighting back is an enemy while it is on the party") {
	Monster cow = monster(false, MonsterState::Chase);
	CHECK(monsterDot(cow, false) == MonsterDot::Enemy);
	cow.state = MonsterState::Wander;
	CHECK(monsterDot(cow, false) == MonsterDot::Friend);
}

TEST_CASE("far-sight-dot-colours: one fighting for the party is a friend") {
	Monster wolf = monster(true, MonsterState::Attack);
	wolf.fightsFor = 10.f;
	CHECK(monsterDot(wolf, false) == MonsterDot::Friend);
}

TEST_CASE("far-sight-dot-colours: a corpse till looted, not while it dies") {
	Monster dead = monster(true, MonsterState::Dead);
	dead.health = 0;
	CHECK(monsterDot(dead, false) == MonsterDot::Corpse);
	CHECK(monsterDot(dead, true) == MonsterDot::None);
	dead.timer = 1.f;
	CHECK(monsterDot(dead, false) == MonsterDot::None);

	dead.timer = 0.f;
	FarSightDots dots;
	addMonsterDot(dots, dead, false);
	addMonsterDot(dots, monster(true), false);
	addMonsterDot(dots, monster(false), false);
	CHECK(dots.corpses == std::vector<PlanPoint>{{3.f, 4.f}});
	CHECK(dots.enemies.size() == 1);
	CHECK(dots.friends.size() == 1);
}

TEST_CASE(
	"far-sight-dot-colours: items from expert; a plant needs Foraging, a lying item does not; a picked one none"
) {
	std::vector<ForageSpot> spots(3);
	for (size_t i = 0; i < spots.size(); i++)
		spots[i].key = "spot" + std::to_string(i);
	spots[1].lying = true;
	spots[2].lying = true;
	MapState state;
	state.picked = {"spot2"};
	ForageState forage;
	forage.enter(state, spots);
	const auto count = [&](bool forages, Rank rank) {
		FarSightDots dots;
		addItemDots(dots, forage, forages, rank);
		return dots.items.size();
	};
	CHECK(count(true, Rank::Normal) == 0);
	CHECK(count(true, Rank::Expert) == 2);
	CHECK(count(false, Rank::Expert) == 1); // the lying one
}

TEST_CASE("far-sight-dot-colours: chests from master while something is in them") {
	MapState state;
	state.chests["half"].gold = 5;
	state.chests["emptied"] = {};
	ChestState chests;
	chests.enter(state, {chest("shut"), chest("half"), chest("emptied")}, tables());
	const TrapState traps;
	CHECK(trapDots(chests, traps, Rank::Expert) == 0);
	CHECK(trapDots(chests, traps, Rank::Master) == 2);
}

TEST_CASE("far-sight-dot-colours: armed traps from master, a trapped chest once; secret doors from grandmaster") {
	const IndoorMap map = rooms();
	const std::vector<PlacedChest> placed = {chest("nook", "needle")};
	ChestState chests;
	chests.enter({}, placed, tables());
	TrapState traps;
	traps.enter({}, placed, &map, tables());
	CHECK(trapDots(chests, traps, Rank::Expert) == 0);
	CHECK(trapDots(chests, traps, Rank::Master) == 2); // the chest once, the plate

	FarSightDots dots;
	addChestAndTrapDots(dots, chests, traps, Rank::Master);
	CHECK(dots.secrets.empty());
	addChestAndTrapDots(dots, chests, traps, Rank::Grandmaster);
	CHECK(dots.secrets.size() == 2); // the door's two faces

	for (size_t i = 0; i < traps.all().size(); i++)
		traps.spend(i);
	FarSightDots spent;
	addChestAndTrapDots(spent, chests, traps, Rank::Grandmaster);
	CHECK(spent.traps.size() == 1); // the chest, disarmed, still shut
	CHECK(spent.secrets.empty());
}
