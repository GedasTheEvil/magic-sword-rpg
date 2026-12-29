// The map checker (plan map-check): the broken maps in tests/maps/ (a one-way drop, a door locked behind itself, a
// link without its way back, an arrival in a crawlspace), small indoor maps (steps out of a pit, a switch, a lift)
// and regions (a plateau past a cliff, a row of boxes, edges that do not lead back), the lights. make check runs
// bin/mapcheck on the shipped maps.
#include "../../external/doctest/doctest.h"
#include "../../src/world/map_check.h"
#include "../../src/world/tables.h"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace {

const Tables& tables() {
	static const Tables loaded = [] {
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		REQUIRE(t.has_value());
		return *t;
	}();
	return loaded;
}

// Maps by directory name, loaded from `root` (bin/mapcheck's way without the decor's boxes and flames).
class Maps {
  public:
	explicit Maps(std::string root) : root(std::move(root)) {}
	const CheckedMap* find(const std::string& name) {
		auto [it, added] = maps.try_emplace(name);
		if (!added)
			return it->second.get();
		const std::string dir = root + "/" + name;
		std::vector<std::string> errors;
		auto map = std::make_unique<CheckedMap>();
		map->dir = dir;
		if (std::filesystem::exists(dir + "/indoor.map"))
			map->indoor = loadIndoor(dir, tables(), errors);
		else if (std::filesystem::exists(dir + "/region.map"))
			map->region = loadRegion(dir, tables(), errors);
		for (const std::string& e : errors)
			MESSAGE(e);
		if (map->indoor || map->region)
			it->second = std::move(map);
		return it->second.get();
	}
	MapReport check(const std::string& name) {
		const CheckedMap* map = find(name);
		REQUIRE(map != nullptr);
		return checkMap(*map, [this](const std::string& other) { return find(other); });
	}

  private:
	std::string root;
	std::map<std::string, std::unique_ptr<CheckedMap>> maps;
};

bool has(const std::vector<std::string>& lines, std::string_view part) {
	for (const std::string& l : lines)
		if (l.find(part) != std::string::npos)
			return true;
	return false;
}

void show(const MapReport& r) {
	for (const std::string& e : r.errors)
		MESSAGE(e);
	for (const std::string& w : r.warnings)
		MESSAGE(w);
}

// A 64 x 64 m region (32 cells a side) over water at 0, `lines` added; sample (i, j) at `height(i, j)`.
template <typename Height> CheckedMap regionOf(const std::string& name, const std::string& lines, Height height) {
	CheckedMap map;
	map.dir = "maps/" + name;
	Region r;
	MapErrors errors("r");
	r.text = parseRegionText(
		"region " + name + "\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\nwater 0\n" + lines,
		errors
	);
	REQUIRE(errors.empty());
	r.width = r.depth = 32;
	for (int j = 0; j < 32; j++)
		for (int i = 0; i < 32; i++)
			r.heights.push_back(height(i, j));
	r.surfaces.assign(32 * 32, SurfaceKind::Grass);
	map.region = std::move(r);
	return map;
}

const auto FLAT = [](int, int) { return 1.f; };

} // namespace

TEST_CASE("map check: a drop into a pit with no way up is one-way") {
	Maps maps("tests/maps");
	const MapReport r = maps.check("pit");
	show(r);
	REQUIRE(r.errors.size() == 1);
	CHECK(has(r.errors, "tests/maps/pit/indoor.map: a one-way drop from 4,"));
	CHECK(has(r.errors, "no way back from there to an exit"));
}

TEST_CASE("map check: a pit with steps out of it is fine") {
	CheckedMap map;
	map.dir = "maps/pit-stair";
	// Steps of 0.5 m up from the pit, south of it, to a floor at the room's height west of them.
	MapErrors fine("m");
	map.indoor = parseIndoorText(
		"indoor pit\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 2 0 2\n"
		"sector room floor 0 ceil 4 poly 0,0 4,0 4,4 0,4\n"
		"sector pit floor -3 ceil 4 poly 4,0 8,0 8,4 4,4\n"
		"sector s1 floor -2.5 ceil 4 poly 4,4 8,4 8,5 4,5\n"
		"sector s2 floor -2 ceil 4 poly 4,5 8,5 8,6 4,6\n"
		"sector s3 floor -1.5 ceil 4 poly 4,6 8,6 8,7 4,7\n"
		"sector s4 floor -1 ceil 4 poly 4,7 8,7 8,8 4,8\n"
		"sector s5 floor -0.5 ceil 4 poly 4,8 8,8 8,9 4,9\n"
		"sector top floor 0 ceil 4 poly 0,4 4,4 4,5 4,6 4,7 4,8 4,9 0,9\n",
		fine
	);
	checkIndoor(*map.indoor, tables(), fine);
	for (const std::string& e : fine.all())
		MESSAGE(e);
	REQUIRE(fine.empty());
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(r.errors.empty());
}

TEST_CASE("map check: a door opened only from behind it locks out its switch, its trigger and what lies past it") {
	Maps maps("tests/maps");
	const MapReport r = maps.check("locked");
	show(r);
	CHECK(has(r.errors, "locked/indoor.map:9: the mover's trigger is out of reach: it never moves"));
	CHECK(has(r.errors, "locked/indoor.map:11: the switch is out of reach"));
	CHECK(has(r.errors, "locked/indoor.map:12: the door is out of reach"));
	CHECK(r.errors.size() == 3);
}

TEST_CASE("map check: a switch in reach opens its door, and a use door opens from its face") {
	MapErrors errors("m");
	CheckedMap map;
	map.dir = "maps/open";
	map.indoor = parseIndoorText(
		"indoor open\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 2 0 2\n"
		"sector near floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"
		"sector gate floor 0 ceil 3 poly 4,0 4.5,0 4.5,4 4,4\n"
		"mover gate ceil 0 3 speed 1 trigger switch\n"
		"sector far floor 0 ceil 3 poly 4.5,0 8.5,0 8.5,4 4.5,4\n"
		"switch near wall 3 moves gate\n"
		"sector door2 floor 0 ceil 3 poly 8.5,0 9,0 9,4 8.5,4\n"
		"mover door2 ceil 0 3 speed 1 trigger use key crypt_key\n"
		"sector last floor 0 ceil 3 poly 9,0 13,0 13,4 9,4\n"
		"door last 1 screen smithy_test\n",
		errors
	);
	checkIndoor(*map.indoor, tables(), errors);
	REQUIRE(errors.empty());
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(r.errors.empty());
}

TEST_CASE("map check: a lift carries the party up to a ledge it cannot climb") {
	const std::string head = "indoor lift\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 2 0 2\n"
							 "sector low floor 0 ceil 8 poly 0,0 4,0 4,4 0,4\n"
							 "sector lift floor 0 ceil 8 poly 4,0 6,0 6,4 4,4\n"
							 "sector ledge floor 3 ceil 8 poly 6,0 10,0 10,4 6,4\n"
							 "door ledge 1 screen smithy_test\n";
	for (const bool withLift : {true, false}) {
		MapErrors errors("m");
		CheckedMap map;
		map.dir = "maps/lift";
		map.indoor = parseIndoorText(head + (withLift ? "mover lift floor 0 3 speed 1 trigger step\n" : ""), errors);
		checkIndoor(*map.indoor, tables(), errors);
		REQUIRE(errors.empty());
		const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
		show(r);
		CHECK(has(r.errors, "the door is out of reach") == !withLift);
	}
}

TEST_CASE("map check: a link without its way back, to no map, and an arrival in a crawlspace") {
	Maps maps("tests/maps");
	const MapReport r = maps.check("one-way");
	show(r);
	CHECK(has(r.errors, "one-way/indoor.map:7: the door leads to dead-end, which has no door back here"));
	CHECK(has(r.errors, "one-way/indoor.map:8: the exit leads to no-such-region, which is no region"));
	CHECK(r.errors.size() == 2);
	const MapReport end = maps.check("dead-end");
	show(end);
	CHECK(has(end.errors, "dead-end/indoor.map:6: entrance low at 2,9 is on unwalkable ground"));
	CHECK(end.errors.size() == 1);
}

TEST_CASE("map check: more lights than the game draws meeting in one place warn") {
	std::string lines = "indoor lit\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 2 0 2\n"
						"sector room floor 0 ceil 4 poly 0,0 4,0 4,4 0,4\n";
	for (int i = 0; i < 17; i++)
		lines += "light 2 3 2 radius 6 colour 1 1 1\n";
	MapErrors errors("m");
	CheckedMap map;
	map.dir = "maps/lit";
	map.indoor = parseIndoorText(lines, errors);
	REQUIRE(errors.empty());
	for (const IndoorLight& l : map.indoor->lights)
		map.lights.push_back({l.x, l.y, l.z, l.radius});
	MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	REQUIRE(r.warnings.size() == 1);
	CHECK(has(r.warnings, "maps/lit/indoor.map: warning: 17 lights reach"));
	map.lights.pop_back();
	r = checkMap(map, [](const std::string&) { return nullptr; });
	CHECK(r.warnings.empty());
}

TEST_CASE("map check: region-borders: what the party deals with past the walk limit is an error, scenery is not") {
	const CheckedMap map = regionOf(
		"isle",
		"start 20 20\ndoor 30 4 screen smithy_test\nmonster rat 5 30\nwalker linas 20 20 path 20,30;60,30\n"
		"sound river 2 2 radius 3\n",
		FLAT
	);
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	CHECK(has(r.errors, "maps/isle/region.map:7: the door at 30,4 is past the walk limit"));
	CHECK(has(r.errors, "maps/isle/region.map:8: monster rat at 5,30 is past the walk limit"));
	CHECK(has(r.errors, "maps/isle/region.map:9: walker linas's point at 60,30 is past the walk limit"));
	CHECK_FALSE(has(r.errors, "region.map:10:")); // the river's sound
}

TEST_CASE("map check: a plateau past a cliff keeps its door and monster out of reach; a row of boxes blocks a way") {
	// The plateau (samples 21 to 27, x and z 42 to 54) 5 m over the rest.
	const auto plateau = [](int i, int j) { return i >= 21 && i <= 27 && j >= 21 && j <= 27 ? 6.f : 1.f; };
	const CheckedMap island = regionOf(
		"isle",
		"start 10 10\ndoor 48 48 screen smithy_test\nmonster rat 50 46\n",
		plateau
	);
	MapReport r = checkMap(island, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(has(r.errors, "maps/isle/region.map:7: the door at 48,48 is out of reach"));
	CHECK(has(r.errors, "maps/isle/region.map:8: monster rat at 50,46 is out of reach"));
	CHECK(r.errors.size() == 2);

	const CheckedMap dry = regionOf("isle", "start 10 10\ndoor 48 48 screen smithy_test\nmonster rat 50 46\n", FLAT);
	r = checkMap(dry, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(r.errors.empty());

	// A wall of boxes (2 m high) across the region at z 30: the start's side is left; the door past it is not reached.
	CheckedMap walled = regionOf("walled", "start 10 10\ndoor 32 50 screen smithy_test\n", FLAT);
	for (float x = 1.f; x < 64.f; x += 2.f)
		walled.obstacles.push_back({{1.f, 0.5f, 0.f, 0.f, 2.f}, x, 1.f, 30.f, 0.f, true, true});
	r = checkMap(walled, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(has(r.errors, "the door at 32,50 is out of reach"));
}

TEST_CASE("map check: a walker's place and path points on the plateau are out of reach (plan village-walkers)") {
	const auto plateau = [](int i, int j) { return i >= 21 && i <= 27 && j >= 21 && j <= 27 ? 6.f : 1.f; };
	const CheckedMap map = regionOf("isle", "start 10 10\nwalker linas 12 12 path 20,12;48,48\n", plateau);
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(has(r.errors, "maps/isle/region.map:7: walker linas's point 48,48 is out of reach"));
	CHECK(has(r.errors, "walker linas's way from 20,12 to 48,48 is shut at 41.9,40.2")); // plan creatures-fences
	CHECK(r.errors.size() == 2);
}

TEST_CASE(
	"map check: a forage spot on the plateau is out of reach; one beside it is picked from below (plan foraging)"
) {
	const auto plateau = [](int i, int j) { return i >= 21 && i <= 27 && j >= 21 && j <= 27 ? 6.f : 1.f; };
	const CheckedMap map = regionOf(
		"isle",
		"start 10 10\nforage chanterelle 12 12 count 3 radius 2\nforage bilberry 48 48\n",
		plateau
	);
	const MapReport r = checkMap(map, [](const std::string&) { return nullptr; });
	show(r);
	CHECK(has(r.errors, "maps/isle/region.map:8: forage bilberry at 48,48 is out of reach"));
	CHECK(r.errors.size() == 1);
}

TEST_CASE("map check: a music track without a file is an error, none and no line are not (plan map-music)") {
	const auto errorsOf = [](const std::string& text) {
		std::vector<std::string> errors;
		checkMusic(regionOf("a", "start 10 10\n" + text, FLAT), MEDIA_DIR "sounds/music/", errors);
		return errors;
	};
	CHECK(errorsOf("").empty());
	CHECK(errorsOf("music none\n").empty());
	CHECK(errorsOf("music dungeon_1\n").empty());
	const std::vector<std::string> errors = errorsOf("music no_such_track\n");
	REQUIRE(errors.size() == 1);
	CHECK(has(errors, "no such music track: media/sounds/music/no_such_track.ogg"));
	CHECK(has(errors, "maps/a/region.map:"));
}

TEST_CASE("map check: a region's ambience is nature or none, a river's sound runs along water (plan nature-ambience)") {
	const auto dip = [](int i, int) { return i >= 20 && i <= 24 ? -1.f : 1.f; }; // a river along x 44
	const auto errorsOf = [&](const std::string& text) {
		std::vector<std::string> errors;
		checkAmbience(regionOf("a", "start 10 10\n" + text, dip), MEDIA_DIR "sounds/nature/", errors);
		return errors;
	};
	CHECK(errorsOf("").empty());
	CHECK(errorsOf("ambience none\n").empty());
	CHECK(errorsOf("ambience nature\nsound river 44 4 radius 4 path 44,40;44,900\n").empty()); // on past the edge
	CHECK(has(errorsOf("ambience cave\n"), "a region's ambience is 'nature' or 'none', not 'cave'"));
	CHECK(has(errorsOf("sound river 44 4 path 10,40\n"), "sound river: no water within its radius of 10,40"));
	CHECK(has(errorsOf("sound bog 44 4 radius 4\n"), "sound bog: no moss within its radius of 44,4"));
}

TEST_CASE("map check: region edges and doors lead back, or are errors") {
	std::map<std::string, CheckedMap> maps;
	maps.emplace("a", regionOf("a", "start 10 10\nedge north b 1\nedge south c 1\n", FLAT));
	maps.emplace("b", regionOf("b", "start 10 10\nedge south a 1\n", FLAT));
	maps.emplace("c", regionOf("c", "start 10 10\nedge east a 1\ndoor 20 20 map cave entrance in\n", FLAT));
	const FindMap find = [&](const std::string& name) -> const CheckedMap* {
		const auto it = maps.find(name);
		return it == maps.end() ? nullptr : &it->second;
	};
	MapReport r = checkMap(maps.at("a"), find);
	show(r);
	CHECK(has(r.errors, "maps/a/region.map:8: the south edge leads to c, whose north edge does not lead back here"));
	CHECK(r.errors.size() == 1);
	CHECK(checkMap(maps.at("b"), find).errors.empty());
	r = checkMap(maps.at("c"), find);
	show(r);
	CHECK(has(r.errors, "the east edge leads to a, whose west edge does not lead back here"));
	CHECK(has(r.errors, "maps/c/region.map:8: the door leads to cave, which is no indoor map"));
}

TEST_CASE("creatures-fences: a walker's path a fence shuts is an error with its place; a gap in it is none") {
	const std::string lines = "start 10 10\nwalker linas 20 20 path 20,40\n";
	const auto fenced = [&](float gap) { // 0.2 m thin pieces of 2 m across the region at z 30, one left out at x `gap`
		CheckedMap map = regionOf("isle", lines, FLAT);
		for (float x = 1.f; x < 64.f; x += 2.f)
			if (x != gap)
				map.obstacles.push_back({{1.f, 0.1f, 0.f, 0.f, 1.2f}, x, 1.f, 30.f, 0.f, true, true});
		return map;
	};
	const auto none = [](const std::string&) { return nullptr; };
	MapReport r = checkMap(fenced(-1.f), none);
	show(r);
	CHECK(has(r.errors, "maps/isle/region.map:7: walker linas's way from 20,20 to 20,40 is shut at 20,30"));
	r = checkMap(fenced(41.f), none);
	show(r);
	CHECK(r.errors.empty());
	// Its place in a wall.
	CheckedMap walled = regionOf("isle", "start 10 10\nwalker linas 20 20\n", FLAT);
	walled.obstacles.push_back({{1.f, 1.f, 0.f, 0.f, 2.f}, 20.5f, 1.f, 20.f, 0.f, true, true});
	CHECK(has(checkMap(walled, none).errors, "walker linas at 20,20 stands in a wall"));
}

TEST_CASE("map check: a region with a faction needs its tax line (plan lesson-prices)") {
	const auto none = [](const std::string&) { return nullptr; };
	const std::string_view missing = "needs its `tax N` line";
	CHECK(has(checkMap(regionOf("r", "faction baltic\n", FLAT), none).errors, missing));
	CHECK_FALSE(has(checkMap(regionOf("r", "faction baltic\ntax 0\n", FLAT), none).errors, missing));
	CHECK_FALSE(has(checkMap(regionOf("r", "", FLAT), none).errors, missing));
	CHECK_FALSE(has(checkMap(regionOf("r", "faction none\n", FLAT), none).errors, missing));
}
