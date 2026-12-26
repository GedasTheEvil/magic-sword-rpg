// Links between the maps (plan map-links): the door and exit lines, which door the party can use, the trips through
// doors and over edges, the arrival spots and the walkable ground near them, the travel prompt's timing, the dialog
// layout, and every link of the shipped maps resolving to an arrival.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/ui_layout.h"
#include "../../src/render/font.h"
#include "../../src/render/ui_draw.h"
#include "../../src/world/collision.h"
#include "../../src/world/links.h"
#include "../../src/world/tables.h"
#include "../../src/world/people_row.h"
#include "../../src/world/decor_row.h"
#include <cmath>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace {

// A flat 64 x 64 m region (32 cells a side) at height h; water below it where `pool` says.
Region flatRegion(const std::string& lines = "", float h = 1.f) {
	Region r;
	MapErrors errors("r");
	r.text = parseRegionText(
		"region flat\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\n" + lines,
		errors
	);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	r.width = r.depth = 32;
	r.heights.assign(32 * 32, h);
	r.surfaces.assign(32 * 32, SurfaceKind::Grass);
	return r;
}

IndoorMap indoorOf(const std::string& lines) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText("indoor cave\ntextures stone stone stone\nentrance in 2 0 2\n" + lines, errors);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	return map;
}

Body standing(float x, float z, float feet = 1.f) {
	Body b;
	b.x = x;
	b.z = z;
	b.feet = feet;
	return b;
}

} // namespace

TEST_CASE("links: door and exit lines indoors, the region door's yaw") {
	const IndoorMap map = indoorOf(
		"sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
		"door room 0 screen shop_a\n"
		"door room 1 map deeper entrance top\n"
		"exit room 2 map outside\n"
		"exit room 3 map outside entrance in\n"
	);
	REQUIRE(map.doors.size() == 4);
	CHECK(map.doors[0].screen == "shop_a");
	CHECK(map.doors[1].map == "deeper");
	CHECK(map.doors[1].entrance == "top");
	CHECK(!map.doors[1].exit);
	CHECK(map.doors[2].exit);
	CHECK(map.doors[2].map == "outside");
	CHECK(map.doors[2].entrance.empty());
	CHECK(map.doors[3].entrance == "in");

	MapErrors errors("m");
	Tables tables;
	tables.textures.push_back({"stone", "indoor/stone", SurfaceKind::Rock, 1});
	const IndoorMap bad = parseIndoorText(
		"indoor b\ntextures stone stone stone\nentrance in 2 0 2\nsector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
		"door room 9 screen x\ndoor hall 0 screen x\nexit room 0 to outside\n",
		errors
	);
	checkIndoor(bad, tables, errors);
	REQUIRE(errors.all().size() == 3);
	CHECK(errors.all()[0].find("exit SECTOR EDGE map REGION") != std::string::npos);
	CHECK(errors.all()[1].find("edges 0 to 3, not 9") != std::string::npos);
	CHECK(errors.all()[2].find("no sector 'hall'") != std::string::npos);

	const Region region = flatRegion("door 10 10 map cave entrance in yaw 90\n");
	CHECK(region.text.doors[0].yawDeg == doctest::Approx(90.f));
}

TEST_CASE("links: a door in reach, where the party looks, on its side and floor") {
	const Region region = flatRegion("door 20 20 screen a\ndoor 30 20 screen b\n");
	const std::vector<DoorSpot> doors = doorSpots(region);
	CHECK(doorInReach(doors, standing(20, 22), 0.f) == 0); // 2 m south, looking north
	CHECK(doorInReach(doors, standing(20, 22), 180.f) == -1); // looking away
	CHECK(doorInReach(doors, standing(20, 23), 0.f) == -1); // 3 m: out of reach
	CHECK(doorInReach(doors, standing(20, 22, 5.f), 0.f) == -1); // far above it
	CHECK(doorInReach(doors, standing(28.5f, 20), 90.f) == -1); // west of b, looking west: a is too far
	CHECK(doorInReach(doors, standing(28.5f, 20), 270.f) == 1); // looking east at b

	// Indoors the wall's line: from inside the room, within reach of any point of it, on its floor.
	const IndoorMap map = indoorOf(
		"sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
		"sector above floor 4 ceil 7 poly 0,0 4,0 4,4 0,4\n"
		"exit room 2 map outside\n"
	);
	const std::vector<DoorSpot> walls = doorSpots(map); // edge 2: the south wall, 4,4 to 0,4
	CHECK(doorInReach(walls, standing(1, 2.5f, 0.f), 180.f) == 0);
	CHECK(doorInReach(walls, standing(1, 2.5f, 4.f), 180.f) == -1); // on the floor above
	CHECK(doorInReach(walls, standing(1, 5.f, 0.f), 0.f) == -1); // behind the wall
}

// plan classic-mouse-mode: a right-click on a door finds it along the view's ray.
TEST_CASE("links: a ray meets a door within its height") {
	// A region's door is a point: a post 1 m round it.
	const Region region = flatRegion("door 20 20 screen a\n");
	const DoorSpot door = doorSpots(region)[0];
	const float eye = door.low + 1.6f;
	const std::optional<float> hit = rayHitsDoor(door, 20.f, eye, 30.f, 0.f, 0.f, -1.f); // 10 m south, looking north
	REQUIRE(hit);
	CHECK(*hit == doctest::Approx(10.f - DOOR_LOOK_RADIUS));
	CHECK(rayHitsDoor(door, 20.5f, eye, 30.f, 0.f, 0.f, -1.f)); // within its radius
	CHECK_FALSE(rayHitsDoor(door, 20.f, eye, 30.f, 0.f, 0.f, 1.f)); // looking away
	CHECK_FALSE(rayHitsDoor(door, 22.f, eye, 30.f, 0.f, 0.f, -1.f)); // beside it
	CHECK_FALSE(rayHitsDoor(door, 20.f, eye, 30.f, 0.f, 0.6f, -0.8f)); // over it

	// Indoors the wall's line, edge 2 of the room: 4,4 to 0,4.
	const IndoorMap map = indoorOf("sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nexit room 2 map outside\n");
	const DoorSpot wall = doorSpots(map)[0];
	const std::optional<float> onWall = rayHitsDoor(wall, 1.f, 1.6f, 1.f, 0.f, 0.f, 1.f); // from inside, looking south
	REQUIRE(onWall);
	CHECK(*onWall == doctest::Approx(3.f));
	CHECK_FALSE(rayHitsDoor(wall, 5.f, 1.6f, 1.f, 0.f, 0.f, 1.f)); // past its end
	CHECK_FALSE(rayHitsDoor(wall, 1.f, 1.6f, 1.f, 1.f, 0.f, 0.f)); // along its line's way, never on it
}

TEST_CASE("links: the trips through doors and exits, and over an edge") {
	const RegionDoor shop{1, 1, "shop", {}, {}, 0.f, 1};
	CHECK(!tripThrough(shop));
	const RegionDoor mine{1, 1, {}, "mine", "south", 0.f, 2};
	REQUIRE(tripThrough(mine));
	CHECK(tripThrough(mine)->map == "mine");
	CHECK(tripThrough(mine)->entrance == "south");

	const IndoorDoor out{"room", 2, {}, "valley", "south", true, 3};
	const std::optional<Trip> back = tripThrough(out, "mine");
	REQUIRE(back);
	CHECK(back->map == "valley");
	CHECK(back->fromMap == "mine");
	CHECK(back->fromEntrance == "south");
	CHECK(back->entrance.empty());

	const Region region = flatRegion("edge north highmoor 2\n");
	CHECK(!tripOver(region, Side::East, 63.6f, 10.f, 0.f));
	const std::optional<Trip> over = tripOver(region, Side::North, 12.f, 0.4f, 10.f);
	REQUIRE(over);
	CHECK(over->map == "highmoor");
	CHECK(over->side == Side::South); // arriving at the neighbour's south edge
	CHECK(over->along == doctest::Approx(12.f));
	CHECK(over->days == 2);
}

TEST_CASE("links: arrivals at an edge, out of a door, at an entrance") {
	const Region region = flatRegion("door 20 30 map mine entrance south yaw 90\ndoor 40 30 map mine entrance east\n");
	std::string error;
	Trip edge;
	edge.side = Side::South;
	edge.along = 70.f; // past the east end: kept inside
	edge.yawDeg = 5.f;
	const std::optional<ArrivalSpot> e = arrivalIn(region, edge, error);
	REQUIRE(e);
	CHECK(e->x == doctest::Approx(64.f - Links::EDGE_INSET));
	CHECK(e->z == doctest::Approx(64.f - Links::EDGE_INSET));
	CHECK(e->yawDeg == doctest::Approx(5.f));
	CHECK(e->feet == doctest::Approx(1.f));

	Trip back;
	back.fromMap = "mine";
	const std::optional<ArrivalSpot> d = arrivalIn(region, back, error);
	REQUIRE(d); // the first door to the mine: yaw 90 looks west
	CHECK(d->x == doctest::Approx(20.f - Links::OUT_OF_DOOR));
	CHECK(d->z == doctest::Approx(30.f));
	CHECK(d->yawDeg == doctest::Approx(90.f));
	back.fromEntrance = "east";
	REQUIRE(arrivalIn(region, back, error));
	CHECK(arrivalIn(region, back, error)->x == doctest::Approx(40.f)); // yaw 0: north of it
	CHECK(arrivalIn(region, back, error)->z == doctest::Approx(30.f - Links::OUT_OF_DOOR));
	back.fromMap = "crypt";
	CHECK(!arrivalIn(region, back, error));
	CHECK(error.find("no door to crypt") != std::string::npos);

	const IndoorMap map = indoorOf("sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nentrance back 3 0 3 yaw 180\n");
	Trip in;
	REQUIRE(arrivalIn(map, in, error)); // the first entrance
	CHECK(arrivalIn(map, in, error)->x == doctest::Approx(2.f));
	in.entrance = "back";
	CHECK(arrivalIn(map, in, error)->yawDeg == doctest::Approx(180.f));
	in.entrance = "roof";
	CHECK(!arrivalIn(map, in, error));
}

TEST_CASE("links: the arrival moves to the nearest walkable ground") {
	// A pool deeper than the party wades west of x = 20 (ground -3, water 0).
	Region region = flatRegion("water 0\n");
	for (int j = 0; j < 32; j++)
		for (int i = 0; i < 11; i++)
			region.heights[static_cast<size_t>(j * 32 + i)] = -3.f;
	const OutdoorGround ground(region);
	const std::optional<Body> dry = standNear(ground, &region, 10.f, 30.f, region.heightAt(10.f, 30.f));
	REQUIRE(dry);
	CHECK(dry->x > 20.f); // the shore, where it wades at most WADE_DEPTH deep
	CHECK(dry->x < 23.f);
	CHECK(-dry->feet <= BodyTuning::WADE_DEPTH + 0.01f);

	// A box where the party would stand: it stands beside it.
	const std::vector<Obstacle> boxes = {{{2.f, 2.f, 0.f, 0.f, 3.f}, 40.f, 1.f, 40.f, 0.f}}; // 4 m square, 3 m high
	const ObstacleGround blocked(ground, boxes);
	const std::optional<Body> beside = standNear(blocked, &region, 40.f, 40.f, 1.f);
	REQUIRE(beside);
	CHECK(std::max(std::abs(beside->x - 40.f), std::abs(beside->z - 40.f)) >= 2.f + BodyTuning::RADIUS - 0.01f);

	// Indoors: out of the wall it was put against.
	const IndoorMap map = indoorOf("sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n");
	const IndoorGround inside(map);
	const std::optional<Body> off = standNear(inside, nullptr, 0.1f, 2.f, 0.f);
	REQUIRE(off);
	CHECK(off->x >= BodyTuning::RADIUS - 0.01f);
}

TEST_CASE("links: the travel prompt asks once at an edge, again after leaving it") {
	const Region region = flatRegion("edge north up 1\nedge east right 1\n");
	EdgeWatch watch;
	CHECK(!watch.update(region, 30.f, 30.f));
	CHECK(watch.update(region, 30.f, 0.4f) == Side::North);
	CHECK(!watch.update(region, 31.f, 0.4f)); // still there after a no
	CHECK(!watch.update(region, 31.f, 2.f)); // not far enough away
	CHECK(!watch.update(region, 31.f, 4.f)); // away: asks again next time
	CHECK(watch.update(region, 31.f, 0.5f) == Side::North);
	CHECK(watch.update(region, 63.6f, 0.5f) == Side::East); // the corner: the nearer edge
	CHECK(!edgeAt(region, 0.4f, 30.f)); // west: no neighbour
}

TEST_CASE("travel-locks: a locked edge asks nothing and goes nowhere until its quest is done") {
	const Region region = flatRegion("edge north up 1 needs grant\nedge east right 1\n");
	const QuestDone none = [](const std::string&) { return false; };
	const QuestDone granted = [](const std::string& quest) { return quest == "grant"; };
	CHECK(region.text.edges[0].needs == "grant");
	EdgeWatch watch;
	CHECK(!watch.update(region, 30.f, 0.4f)); // nobody to ask: locked
	CHECK(!watch.update(region, 30.f, 0.4f, none));
	CHECK(!edgeAt(region, 30.f, 0.4f, none));
	CHECK(!tripOver(region, Side::North, 30.f, 0.4f, 0.f, none));
	CHECK(edgeAt(region, 63.6f, 0.5f, none) == Side::East); // the corner: the open one, though the locked is nearer
	CHECK(tripOver(region, Side::East, 63.6f, 30.f, 0.f, none)); // an edge with no `needs` is open to all

	CHECK(watch.update(region, 30.f, 0.4f, granted) == Side::North); // standing there as it opens
	const std::optional<Trip> trip = tripOver(region, Side::North, 30.f, 0.4f, 0.f, granted);
	REQUIRE(trip);
	CHECK(trip->map == "up");
}

TEST_CASE("door-prompt-names: a door says its building's name, on one message line on the narrowest window") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	CHECK(doorPrompt(buildingName(*tables, "prince_terem"), false) == "The prince's terem: Space to enter");
	CHECK(buildingName(*tables, "kernave_pirtis") == "The pirtis");
	CHECK(buildingName(*tables, "no_row_yet") == "No row yet"); // the id's words
	CHECK(doorPrompt("Bat cave", true) == "Bat cave: Space to go out");
	Font title, heading, font, small;
	int generation = -1;
	ui::ensureScreenFonts(title, heading, font, small, 8.f, generation);
	const float room = ui::partyBar(400.f / 3.f).message.w; // 4:3
	for (const BuildingRow& b : tables->buildings) {
		CAPTURE(b.id);
		CHECK(font.TextWidth(doorPrompt(b.name, false).c_str()) + 6.f < room);
	}
}

TEST_CASE("links: names and map directories") {
	CHECK(displayName("smithy_riverdale") == "Smithy riverdale");
	CHECK(displayName("test-dungeon") == "Test dungeon");
	CHECK(displayName("").empty());
	CHECK(mapName("content/maps/test/test-region") == "test-region");
	CHECK(mapName("content/maps/test/test-region/") == "test-region");
	CHECK(siblingMap("content/maps/test/test-region/", "test-dungeon") == "content/maps/test/test-dungeon");
	CHECK(siblingMap("content/maps/test/test-region", "bat-cave") == "content/maps/dungeons/bat-cave"); // another group
	CHECK(siblingMap("elsewhere/a", "b") == "elsewhere/b"); // no folder named maps: beside it
}

TEST_CASE("links: a map's shown name is its title line, else its directory's (plan kernave-city)") {
	CHECK(mapTitle(readMapHeader("region kernave\ntitle Kernavė\n", "region"), "maps/kernave") == "Kernavė");
	CHECK(mapTitle(readMapHeader("region test-north\n", "region"), "maps/test-north/") == "Test north");
	CHECK(mapTitle("content/maps/regions/kernave") == "Kernavė");
	CHECK(mapTitle("content/maps/regions/pagirys") == "Pagirys");
	CHECK(mapTitle("content/maps/dungeons/bat-cave") == "Bat cave"); // an indoor map without a title
	CHECK(mapTitle("content/maps/none-such") == "None such");
}

TEST_CASE("links: the dialog layout keeps its parts on the page, apart") {
	for (const bool picture : {true, false})
		for (int options = 1; options <= 2; options++) {
			const ui::DialogLayout l = ui::dialogLayout(picture, options);
			CHECK(l.title.within(l.page));
			CHECK(l.band.within(l.page));
			CHECK(l.text.within(l.page));
			CHECK(!l.text.overlaps(l.band));
			CHECK(!l.title.overlaps(l.band));
			CHECK((l.picture.w > 0.f) == picture);
			if (picture) {
				CHECK(l.picture.within(l.page));
				CHECK(!l.picture.overlaps(l.text));
			}
			REQUIRE(l.options.size() == static_cast<size_t>(options));
			for (size_t i = 0; i < l.options.size(); i++) {
				CHECK(l.options[i].within(l.page));
				CHECK(!l.options[i].overlaps(l.text));
				CHECK(ui::dialogOptionAt(l, l.options[i].cx(), l.options[i].cy()) == static_cast<int>(i));
				if (i > 0)
					CHECK(!l.options[i].overlaps(l.options[i - 1]));
			}
			CHECK(ui::dialogOptionAt(l, l.page.x + 0.5f, l.page.y + l.page.h - 0.5f) == -1);
		}
}

TEST_CASE("village-npcs: the building screen and the talk box keep their parts apart, on the page") {
	auto check = [](const ui::TalkLayout& l) {
		std::vector<ui::Rect> parts = {l.title, l.band, l.text};
		for (const ui::PersonCard& c : l.people) {
			parts.push_back(c.face);
			parts.push_back(c.label);
		}
		parts.insert(parts.end(), l.options.begin(), l.options.end());
		for (size_t a = 0; a < parts.size(); a++) {
			CHECK(parts[a].within(l.page));
			for (size_t b = a + 1; b < parts.size(); b++)
				CHECK_FALSE(parts[a].overlaps(parts[b]));
		}
		CHECK(l.text.h > 25.f); // room for a topic's text
		CHECK(l.page.y >= ui::SCREEN_BOTTOM); // the party bar never covered
		for (size_t i = 0; i < l.options.size(); i++)
			CHECK(ui::talkOptionAt(l, l.options[i].cx(), l.options[i].cy()) == static_cast<int>(i));
		for (size_t i = 0; i < l.people.size(); i++)
			CHECK(ui::talkPersonAt(l, l.people[i].face.cx(), l.people[i].face.cy()) == static_cast<int>(i));
		CHECK(ui::talkPersonAt(l, l.text.cx(), l.text.cy()) == -1);
	};
	for (int options = 1; options <= 8; options++) {
		CAPTURE(options);
		for (int people = 0; people <= 4; people++) {
			CAPTURE(people);
			check(ui::buildingLayout(people, std::vector<ui::TalkTitle>(static_cast<size_t>(options))));
		}
		if (options <= 6) {
			const ui::TalkLayout box = ui::talkBoxLayout(std::vector<ui::TalkTitle>(static_cast<size_t>(options)));
			check(box);
			CHECK(box.people.size() == 1);
			CHECK(box.page.w < ui::CANVAS_W); // a box over the view
		}
	}
}

TEST_CASE("village-shops: the shop page keeps its parts apart; the shelf and a pack share a cell size in the field") {
	for (int options = 1; options <= 5; options++) {
		CAPTURE(options);
		const ui::TalkLayout l = ui::shopLayout(options);
		REQUIRE(l.people.size() == 1);
		std::vector<ui::Rect> parts = {l.title, l.band, l.text, l.people[0].face, l.people[0].label};
		parts.insert(parts.end(), l.options.begin(), l.options.end());
		for (size_t a = 0; a < parts.size(); a++) {
			CHECK(parts[a].within(l.page));
			for (size_t b = a + 1; b < parts.size(); b++)
				CHECK_FALSE(parts[a].overlaps(parts[b]));
		}
		CHECK(l.people[0].face.w > 15.f);
		for (size_t i = 0; i < l.options.size(); i++)
			CHECK(ui::talkOptionAt(l, l.options[i].cx(), l.options[i].cy()) == static_cast<int>(i));
	}
	const ui::TalkLayout l = ui::shopLayout(4);
	const ui::FieldGrid shelf = ui::fieldGrid(l.text, 16, 9, 16), pack = ui::fieldGrid(l.text, 14, 9, 16);
	CHECK(shelf.cell == doctest::Approx(pack.cell));
	CHECK(shelf.cell > 4.5f); // about the character screen's cells
	for (const ui::FieldGrid& g : {shelf, pack}) {
		CHECK(g.grid.within(l.text));
		CHECK(g.heading.within(l.text));
		CHECK_FALSE(g.grid.overlaps(g.heading));
		const ui::Rect corner = ui::fieldCells(g, g.cols - 1, g.rows - 1, 1, 1); // the bottom right cell
		CHECK(ui::fieldCellAt(g, corner.cx(), corner.cy()) == std::pair{g.cols - 1, g.rows - 1});
		const ui::Rect first = ui::fieldCells(g, 0, 0, 2, 3); // a 2 x 3 item at the top left
		CHECK(first.y + first.h == doctest::Approx(g.grid.y + g.grid.h));
		CHECK(ui::fieldCellAt(g, first.x + 0.1f, first.y + 0.1f) == std::pair{0, 2});
		CHECK_FALSE(ui::fieldCellAt(g, g.heading.cx(), g.heading.cy()));
	}
}

TEST_CASE("links: every door, exit and edge of the shipped maps leads to walkable ground") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const std::string maps = CONTENT_DIR "maps";
	auto arrive = [&](const Trip& trip, const std::string& from) {
		INFO(from << " -> " << trip.map);
		const std::string dir = Paths::findDir(maps, trip.map);
		std::string error;
		if (std::filesystem::exists(dir + "/indoor.map")) {
			const std::optional<IndoorMap> map = loadIndoor(dir, *tables, errors);
			REQUIRE(map);
			const std::optional<ArrivalSpot> spot = arrivalIn(*map, trip, error);
			INFO(error);
			REQUIRE(spot);
			const IndoorGround ground(*map);
			CHECK(standNear(ground, nullptr, spot->x, spot->z, spot->feet));
		} else {
			const std::optional<Region> region = loadRegion(dir, *tables, errors);
			REQUIRE(region);
			const std::optional<ArrivalSpot> spot = arrivalIn(*region, trip, error);
			INFO(error);
			REQUIRE(spot);
			const OutdoorGround ground(*region);
			CHECK(standNear(ground, &*region, spot->x, spot->z, spot->feet));
		}
	};
	int links = 0;
	for (const std::string& dir : Paths::mapDirs(maps)) {
		const std::string name = mapName(dir);
		if (std::filesystem::exists(dir + "/indoor.map")) {
			const std::optional<IndoorMap> map = loadIndoor(dir, *tables, errors);
			REQUIRE(map);
			for (const IndoorDoor& d : map->doors)
				if (const std::optional<Trip> trip = tripThrough(d, name)) {
					arrive(*trip, name);
					links++;
				}
			continue;
		}
		const std::optional<Region> region = loadRegion(dir, *tables, errors);
		REQUIRE(region);
		for (const RegionDoor& d : region->text.doors)
			if (const std::optional<Trip> trip = tripThrough(d)) {
				arrive(*trip, name);
				links++;
			}
		for (size_t s = 0; s < 4; s++)
			if (const std::optional<Trip> trip = tripOver(*region, static_cast<Side>(s), 60.f, 60.f, 0.f)) {
				arrive(*trip, name);
				links++;
			}
	}
	CHECK(errors.empty());
	CHECK(links >= 4); // the mine door and its exit, north and back south
}

TEST_CASE("links: the test region's mine door, in reach from the standing stones, leads into test-dungeon") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "test-region"), *tables, errors);
	REQUIRE(region);
	const float x = 118.f, z = 214.f; // 8 m north of 118 222, 2 m south of the door
	const int door = doorInReach(doorSpots(*region), standing(x, z, region->heightAt(x, z)), 0.f);
	REQUIRE(door >= 0);
	const std::optional<Trip> trip = tripThrough(region->text.doors[static_cast<size_t>(door)]);
	REQUIRE(trip);
	CHECK(trip->map == "test-dungeon");
	CHECK(trip->entrance == "south");
	CHECK(errors.empty());
}

// The party bar is never covered (user 2026-12-15): every page over the game's view or screen stays above it.
TEST_CASE("village-npcs: no screen page reaches down over the party bar and its message line") {
	for (const ui::Rect& page : {ui::SPELLBOOK_PAGE, ui::DIALOG_PAGE, ui::QUESTION_PAGE})
		CHECK(page.y >= ui::SCREEN_BOTTOM);
	for (int people = 0; people <= 4; people++)
		for (int options = 1; options <= 8; options++) {
			const ui::TalkLayout l = ui::buildingLayout(
				people,
				std::vector<ui::TalkTitle>(static_cast<size_t>(options))
			);
			CHECK(l.text.y >= ui::SCREEN_BOTTOM);
			for (const ui::Rect& tile : l.options)
				CHECK(tile.y >= ui::SCREEN_BOTTOM);
			for (const ui::PersonCard& c : l.people)
				CHECK(c.label.y >= ui::SCREEN_BOTTOM);
		}
}
