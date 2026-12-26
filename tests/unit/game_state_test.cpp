// All the game's mutable state in GameState (plan game-state-complete): each map's state (kills, forage picks, movers)
// kept in GameState::maps across a leave and a re-enter, the stable keys a save names things by, and a new game's
// state made apart from its play (newGameState).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/fight_state.h"
#include "../../src/rules/forage.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/calendar.h"
#include "../../src/world/collision.h"
#include "../../src/world/game_time.h"
#include "../../src/world/indoor.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monsters.h"
#include "../../src/world/movers.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/monster_row.h"
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

MonsterRow row(const char* id) {
	MonsterRow r;
	r.id = id;
	r.name = id;
	r.hp = 5;
	r.size = 1.f;
	r.sight = 15.f;
	r.reach = 2.f;
	return r;
}

Region flat() {
	Region r;
	r.width = r.depth = 64;
	r.heights.assign(64 * 64, 0.f);
	r.surfaces.assign(64 * 64, SurfaceKind::Grass);
	return r;
}

// The keys of the monsters `lines` place on a flat region (rows rat and bat).
std::vector<std::string> keysOf(std::vector<PlacedMonster> lines) {
	Region region = flat();
	Tables tables;
	tables.monsters = {row("rat"), row("bat")};
	region.text.monsters = std::move(lines);
	const Monsters monsters(MonsterGround(region), tables, {}, 1);
	std::vector<std::string> keys;
	for (const Monster& m : monsters.all)
		keys.push_back(m.key);
	return keys;
}

// The test rooms of movers_test: a door sector between two rooms, its ceiling a door.
IndoorMap doorMap() {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(
		"indoor test\ntextures stone stone stone\nentrance in 2 0 2\n"
		"sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
		"sector door floor 0 ceil 3 poly 4,0 4.5,0 4.5,4 4,4\n"
		"sector far floor 0 ceil 3 poly 4.5,0 8.5,0 8.5,4 4.5,4\n"
		"mover door ceil 0 3 speed 2 trigger use\n",
		errors
	);
	REQUIRE(errors.empty());
	return map;
}

} // namespace

TEST_CASE("game-state-complete: a map's kills, picks and movers survive leaving it and coming back") {
	const Tables& tables = shipped().tables;
	Party party = defaultParty(shipped().party);
	MapStates maps; // GameState::maps
	Region field = flat();
	Tables withRat = tables;
	withRat.monsters = {row("rat")};
	field.text.monsters = {{.id = "rat", .x = 64.f, .z = 62.5f}};
	ModelInfo info;
	const FightState::ShapeOf shapes = [&](const MonsterRow&, std::vector<std::string>&) { return &info; };
	std::vector<std::string> errors;
	Body body;
	body.x = body.z = 64.f;
	const FightParty who{&withRat, &shipped().party, &party, &body, 0.f};

	// The fight: a kill on the field, the party off to a cellar, back.
	FightState fight{1};
	fight.enter(MonsterGround(field), withRat, {}, maps["field"], shapes, errors);
	fight.killNearest(who);
	fight.store(maps["field"]);
	REQUIRE(maps["field"].kills.contains("rat:1#0"));
	fight.enter(MonsterGround(), withRat, {}, maps["cellar"], shapes, errors);
	fight.store(maps["cellar"]);
	FightState fresh{2}; // nothing kept in the fight itself: the map's state is all
	fresh.enter(MonsterGround(field), withRat, {}, maps["field"], shapes, errors);
	CHECK(fresh.alive() == 0);
	CHECK(fresh.corpses() == 1);

	// The forage: a pick kept by its spot's key.
	const ItemRow* item = tables.item("chanterelle");
	const DecorRow* plant = tables.decorRow("plant_chanterelle");
	const std::vector<ForageSpot> spots = {{.item = item, .plant = plant, .key = "chanterelle:1#0"}};
	ForageState forage;
	forage.enter(maps["field"], spots);
	REQUIRE(forage.pick(0, tables, party, 0, {}) >= 0);
	forage.store(maps["field"]);
	forage.enter(maps["cellar"], {});
	ForageState back;
	back.enter(maps["field"], spots);
	CHECK(back.picked(0));

	// The door: opened, the party gone, the map loaded anew from its file, the door still open.
	IndoorMap cellar = doorMap();
	MapMovers movers(cellar);
	movers.trigger(0, [](std::string_view) { return true; });
	Body inRoom;
	for (int i = 0; i < 40; i++)
		movers.update(inRoom, 0.05f, [](std::string_view) { return true; });
	REQUIRE(movers.states()[0].phase == MoverPhase::AtTo);
	maps["cellar"].movers = movers.store();
	CHECK(maps["cellar"].movers.contains("door:ceil"));
	IndoorMap again = doorMap();
	MapMovers restored(again);
	restored.restore(maps["cellar"].movers);
	CHECK(restored.states()[0].phase == MoverPhase::AtTo);
	CHECK(again.sector("door")->ceiling.height == doctest::Approx(3.f));
	IndoorMap untouched = doorMap(); // a map never left: its movers at FROM
	const MapMovers shut(untouched);
	CHECK(untouched.sector("door")->ceiling.height == doctest::Approx(0.f));
}

TEST_CASE("game-state-complete: a monster's key stays when a line of another row is added before its own") {
	const std::vector<std::string> before = keysOf({{.id = "rat", .x = 10.f, .z = 10.f, .count = 2, .radius = 2.f}});
	CHECK(before == std::vector<std::string>{"rat:1#0", "rat:1#1"});
	const std::vector<std::string> after = keysOf({
		{.id = "bat", .x = 30.f, .z = 30.f},
		{.id = "rat", .x = 10.f, .z = 10.f, .count = 2, .radius = 2.f},
	});
	CHECK(after == std::vector<std::string>{"bat:1#0", "rat:1#0", "rat:1#1"});
	// A line of the same row added before: an `id` keeps the key; without one the ordinal moves.
	const std::vector<std::string> named = keysOf({
		{.id = "rat", .x = 30.f, .z = 30.f},
		{.id = "rat", .x = 10.f, .z = 10.f, .key = "den"},
		{.id = "rat", .x = 20.f, .z = 20.f},
	});
	CHECK(named == std::vector<std::string>{"rat:1#0", "den#0", "rat:3#0"});
}

TEST_CASE("game-state-complete: a line's id option: read, checked, unique in its map") {
	MapErrors errors("m");
	const RegionText text = parseRegionText(
		"region r\nmonster rat 1 1 id den\nforage chanterelle 2 2 id patch\nmonster bat 3 3 id den\n"
		"forage bilberry 4 4 id Big!\n",
		errors
	);
	REQUIRE(text.monsters.size() == 2);
	CHECK(text.monsters[0].key == "den");
	REQUIRE(text.forage.size() == 1);
	CHECK(text.forage[0].key == "patch");
	bool again = false, bad = false;
	for (const std::string& e : errors.all()) {
		again = again || e.find("m:4: id 'den' again (first on line 2)") != std::string::npos;
		bad = bad || e.find("m:5: id 'Big!'") != std::string::npos;
	}
	CHECK(again);
	CHECK(bad);
}

TEST_CASE("game-state-complete: a new game's state from its start, apart from its play") {
	const PartyTables& t = shipped().party;
	NewGameStart start{.mapDir = "content/maps/regions/pagirys", .character = 2, .fixed = true, .seed = 1};
	start.camera.body.x = 12.f;
	start.camera.yawDeg = 90.f;
	start.camera.pitchDeg = -10.f;
	const GameState game = newGameState(t, defaultParty(t), start);
	CHECK(game.mapDir == "content/maps/regions/pagirys");
	CHECK(game.cam.body.x == 12.f);
	CHECK(game.cam.yawDeg == 90.f);
	CHECK(game.cam.pitchDeg == -10.f);
	CHECK(game.selected == 2);
	CHECK(game.time.minutes == doctest::Approx(FAIR_MINUTE)); // a run's fixed hour
	CHECK(game.sky == SkyKind::Clear);
	CHECK(game.maps.empty()); // no map visited yet
	CHECK_FALSE(game.turn.on());
	for (const Character& c : game.party.members)
		CHECK(c.conditionSince[0] == game.time.minutes);

	const Date date{.day = 20, .month = 8};
	REQUIRE(gameDayOf(date) > 1);
	NewGameStart played{.mapDir = "m", .minute = 600, .date = date};
	const GameState later = newGameState(t, defaultParty(t), played);
	CHECK(later.time.minutes == doctest::Approx((gameDayOf(date) - 1) * MINUTES_PER_DAY + 600));
	CHECK_FALSE(later.sky.has_value()); // the weather's own
	CHECK(later.selected == 0);
}
