// Outdoor regions (plan map-outdoor): the line format, region.map's keywords and errors, the PNG grids, the height and
// surface lookups.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/links.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/minimap.h"
#include "../../src/world/png_grid.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <string>
#include <vector>

namespace {

// The errors of parsing `text` as region.map, without the file name.
std::vector<std::string> errorsOf(const std::string& text) {
	MapErrors errors("r");
	parseRegionText(text, errors);
	std::vector<std::string> out;
	for (const std::string& e : errors.all())
		out.push_back(e.substr(2)); // "r:"
	return out;
}

bool anyHas(const std::vector<std::string>& list, const std::string& part) {
	for (const std::string& s : list)
		if (s.find(part) != std::string::npos)
			return true;
	return false;
}

const std::string HEAD = "region r\nheights h.png scale 0.05 base -10\nsurfaces s.png\nsurface 0 grass\n";

// A 3 x 2 region: heights 0, 1, 2 on the north row, 10, 11, 12 on the south one; surfaces grass, road, rock / sand.
Region smallRegion(const std::string& extra = "") {
	MapErrors errors("r");
	Region region;
	region.text = parseRegionText(
		"region r\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\nsurface 3 road\nsurface 4 rock\n"
		"surface 7 sand\n" +
			extra,
		errors
	);
	buildRegion(region, {0, 1, 2, 10, 11, 12}, 3, 2, {0, 3, 4, 7, 7, 7}, 3, 2, errors);
	REQUIRE(errors.empty());
	return region;
}

} // namespace

TEST_CASE("map lines: words, comments, blank lines and line numbers") {
	const std::vector<MapLine> lines = splitMapLines("# a comment\n\nregion  a\t b # tail\r\n   \nwater 1");
	REQUIRE(lines.size() == 2);
	CHECK(lines[0].number == 3);
	CHECK(lines[0].words == std::vector<std::string>{"region", "a", "b"});
	CHECK(lines[1].number == 5);
	CHECK(lines[1].words == std::vector<std::string>{"water", "1"});
}

TEST_CASE("a line read against its usage: values, literals, options") {
	MapErrors errors("f");
	const MapLine good{4, {"model", "oak", "1.5", "-2", "yaw", "30"}};
	LineReader r(good, errors, "model NAME X Z [yaw DEG]");
	CHECK(r.word(1) == "oak");
	CHECK(r.number(2, "x") == 1.5f);
	CHECK(r.number(3, "z") == -2.f);
	CHECK(r.optionNumber("yaw", 0.f) == 30.f);
	CHECK(r.ok());
	CHECK(errors.empty());

	auto fails = [](const MapLine& line, const char* usage, const std::string& part) {
		MapErrors e("f");
		LineReader reader(line, e, usage);
		reader.number(2, "x");
		reader.optionInteger("count", 1);
		CHECK_FALSE(reader.ok());
		REQUIRE(e.all().size() == 1);
		CHECK(e.all()[0].starts_with("f:7: "));
		CHECK(e.all()[0].find(part) != std::string::npos);
		CHECK(e.all()[0].find(std::string("(usage: ") + usage + ")") != std::string::npos);
	};
	fails({7, {"model", "oak", "1"}}, "model NAME X Z", "too few words");
	fails({7, {"model", "oak", "1", "2", "3"}}, "model NAME X Z", "too many words");
	fails({7, {"model", "oak", "x1", "2"}}, "model NAME X Z", "x 'x1' is not a number");
	fails({7, {"model", "oak", "nan", "2"}}, "model NAME X Z", "is not a number");
	fails({7, {"model", "oak", "1", "2", "tilt", "3"}}, "model NAME X Z [yaw DEG]", "unknown option 'tilt'");
	fails({7, {"model", "oak", "1", "2", "yaw"}}, "model NAME X Z [yaw DEG]", "without its value");
	fails({7, {"model", "oak", "1", "2", "yaw", "1", "yaw", "2"}}, "model NAME X Z [yaw DEG]", "'yaw' twice");
	fails({7, {"h", "f", "1", "skale", "1"}}, "h FILE X scale S", "expected 'scale', not 'skale'");
	fails({7, {"m", "a", "1", "count", "2.5"}}, "m NAME X [count N]", "count '2.5' is not a whole number");
}

TEST_CASE("region.map: every keyword") {
	MapErrors errors("r");
	const RegionText t = parseRegionText(
		"region riverdale\n"
		"heights heights.png scale 0.05 base -10   # metres per grey step\n"
		"surfaces surfaces.png\n"
		"surface 0 grass\n"
		"surface 12 lakebed\n"
		"water 0.5\n"
		"edge north highmoor 2\n"
		"edge west lowfen 1\n"
		"start 10 20 yaw 90\n"
		"decor tree_oak 120.5 88.0 yaw 30\n"
		"decor tree_pine 1 2\n"
		"monster rat_giant 140 90 count 4 radius 6\n"
		"monster bat 1 1\n"
		"door 200 64 screen smithy_riverdale\n"
		"door 310 40 map old_mine entrance south\n",
		errors
	);
	CHECK(errors.empty());
	CHECK(t.header.name.value == "riverdale");
	CHECK(t.heightsFile == "heights.png");
	CHECK(t.heightScale == 0.05f);
	CHECK(t.heightBase == -10.f);
	CHECK(t.surfacesFile == "surfaces.png");
	CHECK(t.legend[0] == SurfaceKind::Grass);
	CHECK(t.legend[12] == SurfaceKind::Lakebed);
	CHECK_FALSE(t.legend[1].has_value());
	CHECK(t.water == 0.5f);
	CHECK(t.edges[static_cast<int>(Side::North)].region == "highmoor");
	CHECK(t.edges[static_cast<int>(Side::North)].days == 2);
	CHECK(t.edges[static_cast<int>(Side::West)].region == "lowfen");
	CHECK(t.edges[static_cast<int>(Side::East)].region.empty());
	REQUIRE(t.start.has_value());
	CHECK(t.start->x == 10.f);
	CHECK(t.start->yawDeg == 90.f);
	REQUIRE(t.decor.size() == 2);
	CHECK(t.decor[0].id == "tree_oak");
	CHECK(t.decor[0].x == 120.5f);
	CHECK(t.decor[0].yawDeg == 30.f);
	CHECK(t.decor[0].line == 10);
	CHECK(t.decor[1].yawDeg == 0.f);
	REQUIRE(t.monsters.size() == 2);
	CHECK(t.monsters[0].count == 4);
	CHECK(t.monsters[0].radius == 6.f);
	CHECK(t.monsters[1].count == 1);
	REQUIRE(t.doors.size() == 2);
	CHECK(t.doors[0].screen == "smithy_riverdale");
	CHECK(t.doors[0].map.empty());
	CHECK(t.doors[1].map == "old_mine");
	CHECK(t.doors[1].entrance == "south");
	CHECK(t.doors[1].screen.empty());
}

TEST_CASE("region.map: the errors name the line") {
	CHECK(errorsOf(HEAD).empty());
	CHECK(errorsOf(HEAD + "tree 1 2\n") == std::vector<std::string>{"5: unknown keyword 'tree'"});
	CHECK(
		errorsOf("surface 0 grass\n") == std::vector<std::string>{
											 " no 'region NAME' line",
											 " no 'heights FILE scale METRES base METRES' line",
											 " no 'surfaces FILE' line"
										 }
	);
	CHECK(anyHas(errorsOf(HEAD + "region again\n"), "5: 'region' again (first on line 1)"));
	CHECK(anyHas(errorsOf(HEAD + "water 1\nwater 2\n"), "6: 'water' again"));
	CHECK(anyHas(errorsOf(HEAD + "surface 0 dirt\n"), "5: surface 0 again"));
	CHECK(anyHas(errorsOf(HEAD + "surface 1 lava\n"), "5: unknown surface kind 'lava'"));
	CHECK(anyHas(errorsOf(HEAD + "surface 256 grass\n"), "is not 0 to 255"));
	CHECK(anyHas(errorsOf(HEAD + "edge up x 1\n"), "unknown side 'up'"));
	CHECK(anyHas(errorsOf(HEAD + "edge east x 0\n"), "travel days must be 1 or more"));
	CHECK(anyHas(errorsOf(HEAD + "edge east x 1\nedge east y 1\n"), "6: edge east again"));
	CHECK(anyHas(errorsOf(HEAD + "monster rat 1 1 count 0\n"), "count must be 1 or more"));
	CHECK(anyHas(errorsOf(HEAD + "monster rat 1 1 count 2 yaw 90\n"), "no count, no wander")); // plan town-horses
	CHECK(anyHas(errorsOf(HEAD + "monster rat 1 1 wander 3 yaw 90\n"), "no count, no wander"));
	CHECK(anyHas(errorsOf(HEAD + "door 1 1 shop x\n"), "expected 'screen', not 'shop'"));
	CHECK(anyHas(errorsOf(HEAD + "door 1 1 map mine gate x\n"), "expected 'entrance', not 'gate'"));
	CHECK(anyHas(errorsOf("region r\nheights h.png scale 0 base 0\nsurfaces s.png\n"), "2: scale must be above 0"));
}

TEST_CASE("a region's grids: greys to metres, indices to surfaces, the lookups") {
	const Region r = smallRegion();
	CHECK(r.width == 3);
	CHECK(r.depth == 2);
	CHECK(r.sizeX() == 6.f);
	CHECK(r.sizeZ() == 4.f);
	CHECK(r.height(2, 1) == 12.f);
	CHECK(r.height(9, -3) == 2.f); // clamped
	CHECK(r.heightAt(0.f, 0.f) == 0.f);
	CHECK(r.heightAt(2.f, 0.f) == 1.f); // sample (1, 0)
	CHECK(r.heightAt(1.f, 0.f) == doctest::Approx(0.5f));
	CHECK(r.heightAt(1.f, 1.f) == doctest::Approx(5.5f)); // the middle of samples 0, 1, 10, 11
	CHECK(r.heightAt(100.f, 100.f) == 12.f); // past the last sample: the edge's
	CHECK(r.heightAt(-5.f, 2.f) == doctest::Approx(10.f));
	CHECK(r.surfaceAt(0.5f, 0.5f) == SurfaceKind::Grass);
	CHECK(r.surfaceAt(2.f, 1.9f) == SurfaceKind::Road);
	CHECK(r.surfaceAt(5.9f, 0.f) == SurfaceKind::Rock);
	CHECK(r.surfaceAt(3.f, 3.f) == SurfaceKind::Sand);
	CHECK(r.surfaceAt(-1.f, 99.f) == SurfaceKind::Sand); // clamped
	CHECK(r.contains(6.f, 4.f));
	CHECK_FALSE(r.contains(6.1f, 0.f));
}

TEST_CASE("a region's grids: sizes, legend and placed things checked") {
	MapErrors errors("r");
	Region region;
	region.text = parseRegionText(HEAD + "decor oak 7 1\nstart 1 1\nmonster rat 1 -1\ndoor 2 2 screen x\n", errors);
	buildRegion(region, {0, 0, 0, 0, 0, 0}, 3, 2, {0, 0, 0, 0, 0, 0}, 2, 3, errors);
	CHECK(anyHas(errors.all(), "s.png is 2 x 3, h.png 3 x 2: not the same"));

	MapErrors errors2("r");
	buildRegion(region, {0, 0, 0, 0, 0, 0}, 3, 2, {0, 0, 5, 0, 5, 0}, 3, 2, errors2);
	CHECK(anyHas(errors2.all(), "uses index 5 (first at pixel 2, 0) without a 'surface 5 KIND' line"));
	CHECK(anyHas(errors2.all(), "r:5: decor oak is outside the region (x 0 to 6, z 0 to 4)"));
	CHECK(anyHas(errors2.all(), "r:7: monster rat is outside"));
	CHECK(errors2.all().size() == 3); // the start and the door are inside

	MapErrors errors3("r");
	const std::vector<std::uint16_t> big(257 * 2, 0);
	buildRegion(region, big, 257, 2, std::vector<std::uint8_t>(257 * 2, 0), 257, 2, errors3);
	CHECK(anyHas(errors3.all(), "h.png is 257 x 2, not 2 to 256 a side"));
}

TEST_CASE("PNG grids: indexed at 8 and 2 bits through every row filter, 16-bit grey") {
	for (const char* file : {"tests/unit/data/indexed8.png", "tests/unit/data/indexed2.png"}) {
		CAPTURE(file);
		const int levels = std::string(file).find("indexed8") != std::string::npos ? 251 : 4;
		const PngGrid<std::uint8_t> grid = readIndexedPng(file);
		REQUIRE(grid.error.empty());
		REQUIRE(grid.width == 7);
		REQUIRE(grid.height == 10);
		for (int y = 0; y < grid.height; y++)
			for (int x = 0; x < grid.width; x++)
				CHECK(grid.at(x, y) == (x * 3 + y * 5) % levels);
	}
	const PngGrid<std::uint16_t> grey = readGrey16Png("tests/unit/data/grey16.png");
	REQUIRE(grey.error.empty());
	CHECK(grey.width == 7);
	CHECK(grey.at(0, 0) == 0);
	CHECK(grey.at(6, 9) == (6 * 1000 + 9 * 7000) % 65536);
	CHECK(grey.at(3, 2) == 17000);

	CHECK(readGrey16Png("tests/unit/data/grey8.png").error.find("is not a 16-bit grey PNG") != std::string::npos);
	CHECK(readIndexedPng("tests/unit/data/grey8.png").error.find("is not an indexed PNG") != std::string::npos);
	CHECK(readIndexedPng("tests/unit/data/missing.png").error.find("cannot read") != std::string::npos);
}

TEST_CASE("the test region loads") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "test-region"), *tables, errors);
	CHECK(errors.empty());
	REQUIRE(region.has_value());
	CHECK(region->width == MAX_REGION_CELLS);
	CHECK(region->depth == MAX_REGION_CELLS);
	CHECK(region->text.water.has_value());
	CHECK_FALSE(region->text.decor.empty());
	CHECK_FALSE(region->text.monsters.empty());
	// The start is on the road, above the water.
	const RegionStart start = region->text.start.value();
	CHECK(region->surfaceAt(start.x, start.z) == SurfaceKind::Road);
	CHECK(region->heightAt(start.x, start.z) > *region->text.water);

	std::vector<std::string> none;
	CHECK_FALSE(loadRegion(Paths::findDir(CONTENT_DIR "maps", "no-such-region"), *tables, none).has_value());
	CHECK(none == std::vector<std::string>{"cannot read content/maps/no-such-region/region.map"});
}

TEST_CASE("Pagirys and Kernavė join on the river road, five days apart (plans kernave-city, coach)") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> pagirys = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
	const std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	CHECK(errors.empty());
	REQUIRE(pagirys.has_value());
	REQUIRE(kernave.has_value());
	const std::optional<Trip> north = tripOver(*pagirys, Side::North, 277.f, 0.3f, 0.f);
	REQUIRE(north.has_value());
	CHECK(north->map == "kernave");
	CHECK(north->days == 5);
	std::string error;
	const std::optional<ArrivalSpot> there = arrivalIn(*kernave, *north, error);
	CHECK(error.empty());
	REQUIRE(there.has_value());
	CHECK(kernave->surfaceAt(277.f, 509.f) == SurfaceKind::Road); // the road goes on
	const std::optional<Trip> south = tripOver(*kernave, Side::South, 277.f, 511.7f, 180.f);
	REQUIRE(south.has_value());
	CHECK(south->map == "pagirys");
	CHECK(south->days == 5);
	CHECK(arrivalIn(*pagirys, *south, error).has_value());
}

TEST_CASE("Medvėgalis lies seven days west of Kernavė, its fort high over the village (plan pagan-town)") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	const std::optional<Region> town = loadRegion(Paths::findDir(CONTENT_DIR "maps", "medvegalis"), *tables, errors);
	CHECK(errors.empty());
	REQUIRE(kernave.has_value());
	REQUIRE(town.has_value());
	CHECK(town->text.header.title.value == "Medvėgalis");
	CHECK(town->text.header.faction.value == "baltic");
	const std::optional<Trip> west = tripOver(*kernave, Side::West, 0.3f, 319.f, 90.f);
	REQUIRE(west.has_value());
	CHECK(west->map == "medvegalis");
	CHECK(west->days == 7);
	std::string error;
	CHECK(arrivalIn(*town, *west, error).has_value());
	CHECK(error.empty());
	CHECK(kernave->surfaceAt(3.f, 319.f) == SurfaceKind::Road); // the road goes on
	CHECK(town->surfaceAt(509.f, 319.f) == SurfaceKind::Road);
	const std::optional<Trip> east = tripOver(*town, Side::East, 511.7f, 319.f, 270.f);
	REQUIRE(east.has_value());
	CHECK(east->map == "kernave");
	CHECK(east->days == 7);
	CHECK(arrivalIn(*kernave, *east, error).has_value());
	// The fort's top, the bailey half-way up, the village at the foot.
	CHECK(town->heightAt(182.f, 184.f) > town->heightAt(318.f, 306.f) + 45.f);
	CHECK(town->heightAt(234.f, 238.f) > town->heightAt(318.f, 306.f) + 15.f);
}

TEST_CASE("Belozersk lies seven days east of Kernavė, its kremlin on a bluff in the river's bend (plan slavic-town)") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	const std::optional<Region> town = loadRegion(Paths::findDir(CONTENT_DIR "maps", "belozersk"), *tables, errors);
	CHECK(errors.empty());
	REQUIRE(kernave.has_value());
	REQUIRE(town.has_value());
	CHECK(town->text.header.title.value == "Belozersk");
	const std::optional<Trip> east = tripOver(*kernave, Side::East, 511.7f, 285.f, 270.f);
	REQUIRE(east.has_value());
	CHECK(east->map == "belozersk");
	CHECK(east->days == 7);
	std::string error;
	CHECK(arrivalIn(*town, *east, error).has_value());
	CHECK(error.empty());
	CHECK(kernave->surfaceAt(509.f, 285.f) == SurfaceKind::Road); // the road goes on
	CHECK(town->surfaceAt(3.f, 285.f) == SurfaceKind::Road);
	const std::optional<Trip> west = tripOver(*town, Side::West, 0.3f, 285.f, 90.f);
	REQUIRE(west.has_value());
	CHECK(west->map == "kernave");
	CHECK(west->days == 7);
	CHECK(arrivalIn(*kernave, *west, error).has_value());
	// The rampart's ground is level (its pieces join), over the square; water north and east of it.
	for (const float x : {278.f, 303.f, 328.f})
		for (const float z : {169.f, 190.f, 211.f})
			CHECK(town->heightAt(x, z) == doctest::Approx(9.f).epsilon(0.003));
	CHECK(town->heightAt(303.f, 274.f) < 4.5f);
	CHECK(town->heightAt(303.f, 134.f) < -1.f);
	CHECK(town->heightAt(362.f, 185.f) < -1.f);
}

TEST_CASE("the surface kinds of plan village-map: field, forest, moss by name, each with its own minimap tone") {
	CHECK(surfaceKindNamed("field") == SurfaceKind::Field);
	CHECK(surfaceKindNamed("forest") == SurfaceKind::Forest);
	CHECK(surfaceKindNamed("moss") == SurfaceKind::Moss);
	CHECK_FALSE(surfaceKindNamed("bog").has_value());
	CHECK(toneOf(SurfaceKind::Field) == MapTone::Field);
	CHECK(toneOf(SurfaceKind::Moss) == MapTone::Moss);
	CHECK(static_cast<int>(MapTone::Water) == SURFACE_KINDS + 1); // after every kind's tone
}

TEST_CASE("Pagirys (plan village-map) loads: the start in the village, its doors, the rats") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
	REQUIRE(region.has_value());
	CHECK(errors.empty());
	REQUIRE(region->text.start.has_value());
	CHECK(region->text.start->x == 230.f);
	CHECK(region->text.start->z == 316.f);
	// Plan magic-guilds: the two guilds' doors; plan languages: the missionary's; plan coach: the stable's; plan
	// bog-cave: its mouth; plan fire-proving-grounds: its mouth; plan grove-temple: the temple's; plan bandit-camp: the
	// cave's; plan training-tent: the tent in the hill fort.
	CHECK(region->text.doors.size() == 18);
	const auto cave = std::ranges::find(region->text.doors, "bat-cave", &RegionDoor::map); // the outcrop's door
	REQUIRE(cave != region->text.doors.end());
	CHECK(region->surfaceAt(130.f, 230.f) == SurfaceKind::Field);
	CHECK(region->surfaceAt(450.f, 300.f) == SurfaceKind::Forest);
	CHECK(region->surfaceAt(400.f, 168.f) != SurfaceKind::Grass); // the bog: moss or a pool's bed
	// The start looks north into the yard (scenario village-map, solved).
	CHECK(region->text.start->yawDeg == 0.f);
	// The elder's door (the first) is in reach from his porch, a step up, looking north (scenario village-map-elder).
	Body body;
	body.x = 230.f;
	body.z = 258.f;
	body.feet = region->heightAt(body.x, body.z) + 0.3f;
	const std::vector<DoorSpot> doors = doorSpots(*region);
	CHECK(doorInReach(doors, body, 0.f) == 0);
	CHECK(doorInReach(doors, body, 180.f) == -1); // looking away
	// The bat cave's plank door stands at its door line, facing the way out, and is used from in front of its box
	// (plan cave-doors).
	const RegionDoor& mouth = *cave;
	const auto plank = std::ranges::find(region->text.decor, mouth.x, &PlacedDecor::x);
	REQUIRE(plank != region->text.decor.end());
	CHECK(plank->x == mouth.x);
	CHECK(plank->z == mouth.z);
	CHECK(plank->yawDeg == 270.f);
	body.x = mouth.x - 1.f;
	body.z = mouth.z;
	body.feet = region->heightAt(body.x, body.z);
	CHECK(doorInReach(doors, body, 270.f) == static_cast<int>(cave - region->text.doors.begin()));
}
