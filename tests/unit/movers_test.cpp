// Moving doors and lifts (plan map-movers): the mover and switch lines and their checks, the motion, the triggers
// (use, step, switch), the key, the party riding a lift and never squeezed by a door, the mesh's moving part, and the
// test dungeon's door, lift, locked door and secret wall.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/indoor_mesh.h"
#include "../../src/world/movers.h"
#include "../../src/world/tables.h"
#include "../../src/world/item_row.h"
#include "../../src/world/decor_row.h"
#include <string>
#include <string_view>
#include <vector>

namespace {

using BodyTuning::HEIGHT;

Tables smallTables() {
	Tables t;
	t.textures.push_back({"stone", "indoor/stone", SurfaceKind::Rock, 1});
	ItemRow key;
	key.id = "iron_key";
	key.name = "Iron key";
	key.kind = ItemKind::Quest;
	t.items.push_back(key);
	return t;
}

const std::string HEAD = "indoor test\ntextures stone stone stone\nentrance in 2 0 2\n";

// Two 4 x 4 m rooms west and east, a 0.5 m door sector between them (x 4 to 4.5): room's edge 1, door's edges 1 and
// 3, far's edge 3 join.
const std::string ROOMS = "sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
						  "sector door floor 0 ceil 3 poly 4,0 4.5,0 4.5,4 4,4\n"
						  "sector far floor 0 ceil 3 poly 4.5,0 8.5,0 8.5,4 4.5,4\n";

std::vector<std::string> errorsOf(const std::string& text) {
	MapErrors errors("m");
	const IndoorMap map = parseIndoorText(HEAD + text, errors);
	checkIndoor(map, smallTables(), errors);
	return errors.all();
}

IndoorMap mapOf(const std::string& text) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(HEAD + text, errors);
	checkIndoor(map, smallTables(), errors);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	return map;
}

bool contains(const std::vector<std::string>& errors, std::string_view part) {
	for (const std::string& e : errors)
		if (e.find(part) != std::string::npos)
			return true;
	return false;
}

const Carries NO_KEYS = [](std::string_view) { return false; };
const Carries ALL_KEYS = [](std::string_view) { return true; };

Body standing(const IndoorMap& map, float x, float z, float feet = 0.f) {
	const IndoorGround ground(map);
	const std::optional<Body> body = placeBody(ground, x, z, feet);
	REQUIRE(body);
	return *body;
}

// Updates in steps of 0.05 s for `seconds`.
void run(MapMovers& movers, Body& body, float seconds, const Carries& carries = NO_KEYS) {
	for (float t = 0.f; t < seconds; t += 0.05f)
		movers.update(body, 0.05f, carries);
}

size_t triangles(const std::vector<SurfaceMesh>& meshes) {
	size_t n = 0;
	for (const SurfaceMesh& m : meshes)
		n += m.triangles();
	return n;
}

} // namespace

TEST_CASE("movers: the mover and switch lines") {
	const IndoorMap map = mapOf(
		ROOMS + "mover door ceil 0 3 speed 2 trigger use return 4\n"
				"mover far floor 0 1 speed 1 trigger step stay\n"
				"switch room wall 0 moves door far\n"
	);
	REQUIRE(map.movers.size() == 2);
	const IndoorMover& door = map.movers[0];
	CHECK(door.sector == "door");
	CHECK(door.part == MoverPart::Ceiling);
	CHECK(door.from == 0.f);
	CHECK(door.to == 3.f);
	CHECK(door.speed == 2.f);
	CHECK(door.trigger == MoverTrigger::Use);
	CHECK(door.returnSeconds == 4.f);
	CHECK(map.movers[1].part == MoverPart::Floor);
	CHECK(map.movers[1].trigger == MoverTrigger::Step);
	CHECK_FALSE(map.movers[1].returnSeconds);
	REQUIRE(map.switches.size() == 1);
	CHECK(map.switches[0].sector == "room");
	CHECK(map.switches[0].edge == 0);
	CHECK(map.switches[0].moves == std::vector<std::string>{"door", "far"});
}

TEST_CASE("movers: the lines' errors") {
	CHECK(contains(errorsOf(ROOMS + "mover door wall 0 3 speed 1 trigger use\n"), "floor or ceil"));
	CHECK(contains(errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger touch\n"), "use, step or switch"));
	CHECK(contains(errorsOf(ROOMS + "mover door ceil 0 3 speed 0 trigger use\n"), "speed must be above 0"));
	CHECK(contains(errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger use return 2 stay\n"), "not both"));
	CHECK(contains(errorsOf(ROOMS + "mover hall ceil 0 3 speed 1 trigger use\n"), "no sector 'hall'"));
	CHECK(contains(errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger use key gold_key\n"), "unknown key item"));
	CHECK(contains(
		errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger use\nmover door ceil 0 2 speed 1 trigger use\n"),
		"has a mover already"
	));
	CHECK(contains(errorsOf(ROOMS + "mover door ceil -1 3 speed 1 trigger use\n"), "floor is over its ceiling"));
	CHECK(contains(errorsOf(ROOMS + "switch room wall 0 moves far\n"), "sector 'far' has no mover"));
	CHECK(contains(
		errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger use\nswitch room wall 9 moves door\n"),
		"edges 0 to 3"
	));
	// A lift whose top end reaches into the gallery over it.
	CHECK(contains(
		errorsOf(
			"sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nsector loft floor 3 ceil 6 poly 0,0 4,0 4,4 0,4\n"
			"mover room ceil 3 5 speed 1 trigger use\n"
		),
		"at 5 sector room's volume intersects sector loft's"
	));
	CHECK(errorsOf(ROOMS + "mover door ceil 0 3 speed 1 trigger use key iron_key\n").empty());
}

TEST_CASE("movers: a door starts shut, opens when used from its face, and lets the party through") {
	IndoorMap map = mapOf(ROOMS + "mover door ceil 0 3 speed 2 trigger use\n");
	MapMovers movers(map);
	const IndoorGround ground(map);
	CHECK(map.sector("door")->ceiling.height == 0.f);
	CHECK_FALSE(ground.footing(4.25f, 2.f, 0.f, BodyTuning::STEP)); // shut: no room in it
	Body facing = standing(map, 3.f, 2.f);
	CHECK(movers.use(facing, 90.f, NO_KEYS).result == Triggered::Result::None); // looking west, away from it
	movers.update(facing, 0.f, NO_KEYS);
	CHECK(movers.states()[0].phase == MoverPhase::AtFrom);
	const Triggered used = movers.use(facing, 270.f, NO_KEYS);
	CHECK(used.result == Triggered::Result::Moved);
	CHECK(used.opening);
	run(movers, facing, 0.5f);
	CHECK(map.sector("door")->ceiling.height == doctest::Approx(1.f).epsilon(0.05));
	run(movers, facing, 1.5f);
	CHECK(map.sector("door")->ceiling.height == 3.f);
	CHECK(movers.states()[0].phase == MoverPhase::AtTo);
	CHECK(ground.footing(4.25f, 2.f, 0.f, BodyTuning::STEP));
	// Used again it shuts; from the far side too.
	Body far = standing(map, 5.5f, 2.f);
	CHECK(movers.use(far, 90.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, far, 2.f);
	CHECK(map.sector("door")->ceiling.height == 0.f);
}

TEST_CASE("movers: a door with return shuts by itself, and turns back at the party in it") {
	IndoorMap map = mapOf(ROOMS + "mover door ceil 0 3 speed 2 trigger use return 1\n");
	MapMovers movers(map);
	Body body = standing(map, 3.f, 2.f);
	REQUIRE(movers.use(body, 270.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, body, 1.6f); // open after 1.5 s
	CHECK(movers.states()[0].phase == MoverPhase::AtTo);
	run(movers, body, 1.f);
	CHECK(movers.states()[0].phase == MoverPhase::ToFrom);
	run(movers, body, 2.f);
	CHECK(map.sector("door")->ceiling.height == 0.f);

	// Open again; the party steps into the doorway; the door comes down to its head and goes back up.
	REQUIRE(movers.use(body, 270.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, body, 1.6f);
	Body inDoor = standing(map, 4.25f, 2.f);
	inDoor.sector = map.sectorIndex("door");
	float lowest = 3.f;
	for (int i = 0; i < 80; i++) {
		movers.update(inDoor, 0.05f, NO_KEYS);
		lowest = std::min(lowest, map.sector("door")->ceiling.height);
	}
	CHECK(lowest >= inDoor.feet + HEIGHT - 0.11f); // never lower than the party's head (one step's slack)
	CHECK(lowest < 3.f); // it came down to it
}

TEST_CASE("movers: a locked door wants its key") {
	IndoorMap map = mapOf(ROOMS + "mover door ceil 0 3 speed 2 trigger use key iron_key\n");
	MapMovers movers(map);
	Body body = standing(map, 3.f, 2.f);
	const Triggered locked = movers.use(body, 270.f, NO_KEYS);
	CHECK(locked.result == Triggered::Result::Locked);
	CHECK(locked.key == "iron_key");
	run(movers, body, 2.f);
	CHECK(map.sector("door")->ceiling.height == 0.f);
	const Triggered opened = movers.use(body, 270.f, [](std::string_view item) { return item == "iron_key"; });
	CHECK(opened.result == Triggered::Result::Moved);
	CHECK(opened.key == "iron_key");
	run(movers, body, 2.f);
	CHECK(map.sector("door")->ceiling.height == 3.f);
}

TEST_CASE("movers: a lift goes up when stepped on and carries the party; stepped on at the top it comes down") {
	IndoorMap map = mapOf(ROOMS + "mover far floor 0 1 speed 1 trigger step\n");
	MapMovers movers(map);
	const IndoorGround ground(map);
	Body body = standing(map, 2.f, 2.f);
	movers.update(body, 0.05f, NO_KEYS); // on the room: nothing
	CHECK(movers.states()[0].phase == MoverPhase::AtFrom);
	const MoveInput east{1.f, 0.f, 270.f, false, false};
	for (int i = 0; i < 30 && body.sector != map.sectorIndex("far"); i++) {
		moveBody(ground, body, east, 0.05f);
		movers.update(body, 0.05f, NO_KEYS);
	}
	REQUIRE(body.sector == map.sectorIndex("far"));
	CHECK(movers.states()[0].phase == MoverPhase::ToTo);
	run(movers, body, 2.5f);
	CHECK(map.sector("far")->floor.height == 1.f);
	CHECK(body.feet == doctest::Approx(1.f));
	// Off it and on again (by hand).
	body.sector = map.sectorIndex("room");
	movers.update(body, 0.f, NO_KEYS);
	body.sector = map.sectorIndex("far");
	const MapMovers::Update back = movers.update(body, 0.f, NO_KEYS);
	CHECK(back.stepped.result == Triggered::Result::Moved);
	run(movers, body, 2.5f);
	CHECK(map.sector("far")->floor.height == 0.f);
	CHECK(body.feet == doctest::Approx(0.f));
}

TEST_CASE("movers: a lift does not lift the party into its ceiling") {
	IndoorMap map = mapOf(ROOMS + "mover far floor 0 2 speed 1 trigger switch\nswitch room wall 0 moves far\n");
	MapMovers movers(map);
	Body body = standing(map, 6.5f, 2.f); // on the lift: 3 m of room, the party 1.8 m tall
	REQUIRE(body.sector == map.sectorIndex("far"));
	Body user = standing(map, 2.f, 1.f);
	CHECK(movers.use(user, 0.f, NO_KEYS).result == Triggered::Result::Moved); // the switch on the room's north wall
	float highest = 0.f;
	for (int i = 0; i < 60; i++) {
		movers.update(body, 0.05f, NO_KEYS);
		highest = std::max(highest, map.sector("far")->floor.height);
	}
	CHECK(highest <= 3.f - HEIGHT + 0.001f);
	CHECK(highest > 1.f);
}

TEST_CASE("movers: switch movers ignore the use key; a switch moves them") {
	IndoorMap map = mapOf(ROOMS + "mover door ceil 0 3 speed 2 trigger switch\nswitch room wall 0 moves door\n");
	MapMovers movers(map);
	Body facingDoor = standing(map, 3.f, 2.f);
	CHECK(movers.use(facingDoor, 270.f, NO_KEYS).result == Triggered::Result::None);
	CHECK(movers.switchInReach(facingDoor, 270.f) == -1);
	Body facingSwitch = standing(map, 2.f, 1.f);
	CHECK(movers.switchInReach(facingSwitch, 0.f) == 0);
	CHECK(movers.use(facingSwitch, 0.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, facingSwitch, 2.f);
	CHECK(map.sector("door")->ceiling.height == 3.f);
}

TEST_CASE("movers: the mesh's still and moving parts make the whole") {
	IndoorMap map = mapOf(ROOMS + "mover door ceil 0 3 speed 2 trigger use\n");
	MapMovers movers(map);
	const size_t all = triangles(buildIndoorMesh(map));
	const size_t still = triangles(buildIndoorMesh(map, MeshPart::Still));
	const size_t moving = triangles(buildIndoorMesh(map, MeshPart::Moving));
	CHECK(still + moving == all);
	CHECK(moving > 0);
	// The room's three other walls stay still; its east wall (the door's face) moves.
	CHECK(still > 0);
	Body body = standing(map, 3.f, 2.f);
	movers.use(body, 270.f, NO_KEYS);
	run(movers, body, 2.f);
	CHECK(triangles(buildIndoorMesh(map, MeshPart::Still)) == still);
	CHECK(triangles(buildIndoorMesh(map, MeshPart::Moving)) != moving); // the faces are gone, the jambs came
}

TEST_CASE("movers: the test dungeon's door, lift, locked door and secret wall") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	std::optional<IndoorMap> loaded = loadIndoor(Paths::findDir(CONTENT_DIR "maps", "test-dungeon"), *tables, errors);
	for (const std::string& e : errors)
		MESSAGE(e);
	REQUIRE(loaded);
	IndoorMap& map = *loaded;
	MapMovers movers(map);
	const IndoorGround ground(map);
	auto height = [&](const char* sector, MoverPart part) {
		const Sector& s = *map.sector(sector);
		return part == MoverPart::Floor ? s.floor.height : s.ceiling.height;
	};

	// The corridor door, from the south.
	Body body = standing(map, 4.f, 17.f);
	CHECK(movers.use(body, 0.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, body, 2.f);
	CHECK(height("corridor_door", MoverPart::Ceiling) == 3.f);

	// The locked crypt door from the ramp, without and with the crypt key.
	Body ramp = standing(map, -6.5f, 24.f, -1.6f);
	CHECK(movers.use(ramp, 90.f, NO_KEYS).result == Triggered::Result::Locked);
	CHECK(
		movers.use(ramp, 90.f, [](std::string_view item) { return item == "crypt_key"; }).result ==
		Triggered::Result::Moved
	);
	run(movers, ramp, 4.5f);
	CHECK(height("crypt_door", MoverPart::Ceiling) == 2.f);

	// The secret wall from the entry room.
	Body entry = standing(map, 6.5f, 24.f);
	CHECK(movers.use(entry, 270.f, NO_KEYS).result == Triggered::Result::Moved);
	run(movers, entry, 3.5f);
	CHECK(ground.footing(8.25f, 24.f, 0.f, BodyTuning::STEP));

	// The lift: walk onto it from the hall, ride to the gallery, walk off north onto it.
	Body hall = standing(map, 1.f, 8.f);
	movers.update(hall, 0.f, NO_KEYS);
	const MoveInput north{1.f, 0.f, 0.f, false, false};
	for (int i = 0; i < 40 && hall.sector != map.sectorIndex("lift"); i++) {
		moveBody(ground, hall, north, 0.05f);
		movers.update(hall, 0.05f, NO_KEYS);
	}
	REQUIRE(hall.sector == map.sectorIndex("lift"));
	run(movers, hall, 3.f);
	CHECK(height("lift", MoverPart::Floor) == 4.f);
	CHECK(hall.feet == doctest::Approx(4.f));
	for (int i = 0; i < 20; i++)
		moveBody(ground, hall, north, 0.05f);
	CHECK(hall.sector == map.sectorIndex("gallery"));
	CHECK(hall.feet == doctest::Approx(4.f));
}
