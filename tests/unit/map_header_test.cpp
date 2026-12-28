// The map header both kinds share (plan map-common): its lines read by one parser, an indoor map inheriting the
// missing ones from the region its exit leads to, the wake place after the party went down.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/indoor.h"
#include "../../src/world/links.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <optional>
#include <string>
#include <vector>

namespace {

// The header of `text` read line by line as `keyword`'s, with its errors (without the file name).
MapHeader headerOf(const std::string& text, std::vector<std::string>& errors, const char* keyword = "region") {
	MapErrors e("m");
	MapHeader header;
	for (const MapLine& line : splitMapLines(text))
		CHECK(readHeaderLine(line, keyword, header, e));
	for (const std::string& s : e.all())
		errors.push_back(s.substr(2)); // "m:"
	return header;
}

const Tables& shipped() {
	static const Tables tables = [] {
		std::vector<std::string> errors;
		return *loadTables(TABLES_DIR, errors);
	}();
	return tables;
}

} // namespace

TEST_CASE("map header: each line read with its value and line") {
	std::vector<std::string> errors;
	const MapHeader h = headerOf(
		"region pagirys\ntitle The village of  Pagirys # a comment\nfaction baltic\nmusic baltic_1\nambience forest\n"
		"wake pagirys\n",
		errors
	);
	CHECK(errors.empty());
	CHECK(h.name.value == "pagirys");
	CHECK(h.name.line == 1);
	CHECK(h.title.value == "The village of Pagirys"); // its words, one space apart
	CHECK(h.faction.value == "baltic");
	CHECK(h.music.value == "baltic_1");
	CHECK(h.ambience.value == "forest");
	CHECK(h.wake.value == "pagirys");
	CHECK(h.wake.line == 6);
}

TEST_CASE("map header: the name line is the kind's, other lines are not the header's") {
	MapErrors e("m");
	MapHeader h;
	CHECK(readHeaderLine(splitMapLines("indoor cave")[0], "indoor", h, e));
	CHECK(h.name.value == "cave");
	CHECK_FALSE(readHeaderLine(splitMapLines("region cave")[0], "indoor", h, e));
	CHECK_FALSE(readHeaderLine(splitMapLines("decor oak 1 2")[0], "indoor", h, e));
	CHECK(e.empty());
}

TEST_CASE("map header: a line twice, a missing or extra word are errors; none is none") {
	std::vector<std::string> errors;
	const MapHeader h = headerOf("music a\nmusic b\nfaction\nwake x y\ntitle\nambience none\n", errors);
	REQUIRE(errors.size() == 4);
	CHECK(errors[0] == "2: 'music' again (first on line 1)");
	CHECK(errors[1].starts_with("3: too few words"));
	CHECK(errors[2].starts_with("4: too many words"));
	CHECK(errors[3].starts_with("5: too few words"));
	CHECK(h.music.value == "a");
	CHECK(h.ambience.value.empty());
	CHECK(h.ambience.line == 6); // written: not inherited
}

TEST_CASE("map header: both parsers read it, regions and indoor maps") {
	MapErrors e("m");
	const RegionText region = parseRegionText(
		"region r\nwake home\nheights h.png scale 1 base 0\nsurfaces s.png\nmusic m\n",
		e
	);
	CHECK(region.header.name.value == "r");
	CHECK(region.header.wake.value == "home");
	CHECK(region.header.music.value == "m");
	const IndoorMap indoor = parseIndoorText("indoor i\ntextures a b c\nfaction f\nwake w\n", e);
	CHECK(indoor.header.name.value == "i");
	CHECK(indoor.header.faction.value == "f");
	CHECK(indoor.header.wake.value == "w");
	CHECK(e.empty());
}

TEST_CASE("map header: an indoor map inherits the lines it lacks, not those it has") {
	std::vector<std::string> errors;
	const MapHeader region = headerOf("region r\nfaction baltic\nmusic village\nambience birds\nwake home\n", errors);
	MapHeader own = headerOf("music dungeon\nambience none\n", errors, "indoor");
	inheritHeader(own, region);
	CHECK(errors.empty());
	CHECK(own.faction.value == "baltic");
	CHECK(own.faction.line == 0); // inherited
	CHECK(own.wake.value == "home");
	CHECK(own.music.value == "dungeon");
	CHECK(own.ambience.value.empty());
	CHECK(own.name.value.empty()); // the name and the title are its own
	CHECK(own.title.value.empty());
}

TEST_CASE("map header: the tax (plan lesson-prices): a whole percent from 0 to 100, inherited indoors, 0 without") {
	std::vector<std::string> errors;
	const MapHeader region = headerOf("region r\nfaction baltic\ntax 20\n", errors);
	CHECK(taxOf(region) == 20);
	MapHeader cave = headerOf("indoor cave\n", errors, "indoor");
	CHECK(taxOf(cave) == 0);
	inheritHeader(cave, region);
	CHECK(taxOf(cave) == 20);
	CHECK(cave.tax.line == 0);
	MapHeader free = headerOf("tax 0\n", errors, "indoor"); // its own line wins
	inheritHeader(free, region);
	CHECK(taxOf(free) == 0);
	CHECK(errors.empty());
	for (const char* bad : {"tax", "tax -1", "tax 101", "tax none", "tax 2.5", "tax 5 6"}) {
		CAPTURE(bad);
		errors.clear();
		CHECK(headerOf(bad, errors).tax.line == 0);
		CHECK(errors.size() == 1);
	}
	errors.clear();
	headerOf("tax 5\ntax 6\n", errors);
	CHECK(errors.size() == 1);
}

TEST_CASE("map header: readMapHeader takes the header lines only, without errors") {
	const MapHeader h = readMapHeader("region r\nwake w\ndecor oak 1 2\nmonster x\nwake again\n", "region");
	CHECK(h.name.value == "r");
	CHECK(h.wake.value == "w");
}

TEST_CASE("map header: the shipped bat cave and test dungeon inherit the wake place of the region they exit to") {
	std::vector<std::string> errors;
	const std::string maps = CONTENT_DIR "maps";
	const std::optional<Region> pagirys = loadRegion(Paths::findDir(maps, "pagirys"), shipped(), errors);
	REQUIRE(pagirys);
	CHECK(pagirys->text.header.wake.value == "pagirys");
	const std::optional<IndoorMap> mine = loadIndoor(Paths::findDir(maps, "vilkakalnis-mine"), shipped(), errors);
	REQUIRE(mine);
	CHECK(taxOf(mine->header) == 20); // Vilkakalnis' (plan lesson-prices)
	CHECK(mine->header.tax.line == 0);
	for (const char* name : {"bat-cave", "test-dungeon"}) {
		CAPTURE(name);
		const std::optional<IndoorMap> map = loadIndoor(Paths::findDir(maps, name), shipped(), errors);
		REQUIRE(map);
		CHECK(map->header.wake.value == "pagirys");
		CHECK(map->header.wake.line == 0);
	}
	CHECK(errors.empty());
}

TEST_CASE("map header: the party down wakes at the start of the map the wake line names, else of its own") {
	MapHeader h;
	h.wake.value = "pagirys";
	const Trip trip = wakeTrip(h, "content/maps/dungeons/bat-cave");
	CHECK(trip.map == "pagirys");
	CHECK(trip.entrance.empty()); // at its start: no door, no edge
	CHECK(trip.fromMap.empty());
	CHECK_FALSE(trip.side);
	CHECK(wakeTrip(MapHeader{}, "content/maps/test/test-north/").map == "test-north");
}
