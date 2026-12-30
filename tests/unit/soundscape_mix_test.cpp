// The soundscape's choices (plan soundscape, src/rules/soundscape_mix.h): a placed sound's gain and pan by distance and
// bearing, the ambience layers' gains (plan nature-ambience), the map's track and bed.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/soundscape_mix.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace {
float layer(const LayerGains& gains, AmbienceLayer which) { return gains[static_cast<size_t>(which)]; }
} // namespace

TEST_CASE("soundscape: a sound's gain falls with its distance, full near, silent past HEARD_MAX_M") {
	const Listener here{.x = 10.f, .z = 10.f};
	CHECK(heardFrom(here, 10.f, 10.f).gain == doctest::Approx(1.f));
	CHECK(heardFrom(here, 10.f, 10.f).pan == doctest::Approx(0.f));
	CHECK(heardFrom(here, 10.f + HEARD_FULL_M, 10.f).gain == doctest::Approx(1.f));
	const float half = (HEARD_FULL_M + HEARD_MAX_M) / 2.f;
	CHECK(heardFrom(here, 10.f, 10.f - half).gain == doctest::Approx(0.25f));
	CHECK(heardFrom(here, 10.f, 10.f - HEARD_MAX_M).gain == doctest::Approx(0.f));
	CHECK(heardFrom(here, 10.f + 100.f, 10.f).gain == doctest::Approx(0.f));
	// Nearer is never quieter.
	float last = 2.f;
	for (float d = 0.f; d < 50.f; d += 2.5f) {
		const float gain = heardFrom(here, 10.f + d, 10.f).gain;
		CHECK(gain <= last);
		last = gain;
	}
}

TEST_CASE("soundscape: a sound's pan by its bearing from the way the party looks") {
	const Listener north{.yawDeg = 0.f}; // looking -z
	CHECK(heardFrom(north, 0.f, -10.f).pan == doctest::Approx(0.f)); // ahead
	CHECK(heardFrom(north, 0.f, 10.f).pan == doctest::Approx(0.f)); // behind
	CHECK(heardFrom(north, 10.f, 0.f).pan == doctest::Approx(PAN_WIDTH)); // east: right
	CHECK(heardFrom(north, -10.f, 0.f).pan == doctest::Approx(-PAN_WIDTH)); // west: left
	CHECK(heardFrom(north, 10.f, -10.f).pan == doctest::Approx(PAN_WIDTH * 0.70710678f));
	const Listener west{.yawDeg = 90.f}; // anticlockwise from north: looking -x
	CHECK(heardFrom(west, 0.f, -10.f).pan == doctest::Approx(PAN_WIDTH)); // north: right
	CHECK(heardFrom(west, 0.f, 10.f).pan == doctest::Approx(-PAN_WIDTH));
	CHECK(heardFrom(west, -10.f, 0.f).pan == doctest::Approx(0.f).epsilon(1e-5));
}

TEST_CASE("soundscape: the rain layer as plan rain had it, outdoors only, snow silent") {
	AmbienceScene scene{.outdoors = true, .minuteOfDay = 12. * 60., .falling = 0.7f};
	CHECK(layer(layerGains(scene), AmbienceLayer::Rain) == doctest::Approx(0.7f));
	scene.snow = true;
	CHECK(layer(layerGains(scene), AmbienceLayer::Rain) == doctest::Approx(0.f));
	scene.snow = false;
	scene.outdoors = false;
	CHECK(layer(layerGains(scene), AmbienceLayer::Rain) == doctest::Approx(0.f));
	scene.outdoors = true;
	scene.falling = 0.f;
	CHECK(layer(layerGains(scene), AmbienceLayer::Rain) == doctest::Approx(0.f));
}

namespace {
// Open land in nature at noon on the start's day, 25 May.
AmbienceScene mayNoon() {
	return {.outdoors = true, .nature = true, .dayOfYear = dayOfYear(1), .minuteOfDay = 12. * 60.};
}
} // namespace

TEST_CASE("nature-ambience: birds by day, crickets at night, one into the other round the sun's rising and setting") {
	AmbienceScene scene = mayNoon();
	LayerGains gains = layerGains(scene);
	CHECK(layer(gains, AmbienceLayer::Meadow) == doctest::Approx(1.f));
	CHECK(layer(gains, AmbienceLayer::Forest) == doctest::Approx(0.f));
	CHECK(layer(gains, AmbienceLayer::Night) == doctest::Approx(0.f));
	CHECK(loudestLayer(gains) == "meadow");
	scene.minuteOfDay = 0.5 * 60.;
	gains = layerGains(scene);
	CHECK(layer(gains, AmbienceLayer::Meadow) == doctest::Approx(0.f));
	CHECK(layer(gains, AmbienceLayer::Night) == doctest::Approx(voicesOf(Season::Spring).crickets));
	CHECK(loudestLayer(gains) == "night");
	for (const double turn : {sunrise(scene.dayOfYear), sunset(scene.dayOfYear)}) {
		scene.minuteOfDay = turn;
		gains = layerGains(scene);
		CHECK(layer(gains, AmbienceLayer::Meadow) == doctest::Approx(std::sqrt(0.5f)));
		CHECK(layer(gains, AmbienceLayer::Night) > 0.f);
	}
}

TEST_CASE(
	"nature-ambience: the forest's birds for the open land's, the wind on a height, the waters as near as they are"
) {
	AmbienceScene scene = mayNoon();
	scene.place.forest = 1.f;
	CHECK(loudestLayer(layerGains(scene)) == "forest");
	CHECK(layer(layerGains(scene), AmbienceLayer::Meadow) == doctest::Approx(0.f));
	CHECK(layer(layerGains(scene), AmbienceLayer::Wind) == doctest::Approx(0.f));
	scene.place = {.height = 1.f};
	CHECK(loudestLayer(layerGains(scene)) == "wind");
	CHECK(layer(layerGains(scene), AmbienceLayer::Meadow) < 0.5f);
	scene.place = {.river = 0.6f, .lake = 0.3f, .bog = 1.f};
	const LayerGains noon = layerGains(scene);
	CHECK(layer(noon, AmbienceLayer::River) == doctest::Approx(0.6f));
	CHECK(layer(noon, AmbienceLayer::Lake) == doctest::Approx(0.3f));
	CHECK(layer(noon, AmbienceLayer::Bog) == doctest::Approx(0.5f)); // the frogs are loudest at night
	scene.minuteOfDay = 0.5 * 60.;
	CHECK(layer(layerGains(scene), AmbienceLayer::Bog) == doctest::Approx(1.f));
}

TEST_CASE("nature-ambience: rain hushes the birds and plays over them; winter has a breeze and no voices") {
	AmbienceScene scene = mayNoon();
	scene.falling = 1.f;
	CHECK(layer(layerGains(scene), AmbienceLayer::Meadow) == doctest::Approx(1.f - RAIN_HUSH));
	CHECK(layer(layerGains(scene), AmbienceLayer::Rain) == doctest::Approx(1.f));
	scene.falling = 0.f;
	scene.dayOfYear = 14; // January
	scene.place.bog = 1.f;
	const LayerGains winter = layerGains(scene);
	CHECK(layer(winter, AmbienceLayer::Meadow) == doctest::Approx(0.f));
	CHECK(layer(winter, AmbienceLayer::Bog) == doctest::Approx(0.f));
	CHECK(layer(winter, AmbienceLayer::Wind) == doctest::Approx(BREEZE));
}

TEST_CASE("nature-ambience: silent in a house, on a map without it, and indoors but for the map's own bed") {
	AmbienceScene scene = mayNoon();
	scene.place.river = 1.f;
	scene.house = true;
	CHECK(loudestLayer(layerGains(scene)) == "none");
	scene.house = false;
	scene.nature = false;
	CHECK(loudestLayer(layerGains(scene)) == "none");
	scene.outdoors = false;
	CHECK(loudestLayer(layerGains(scene)) == "indoor");
}

TEST_CASE("nature-ambience: the gains go to their target over LAYER_FADE_S, the rain at once") {
	LayerGains target{};
	target[static_cast<size_t>(AmbienceLayer::Night)] = 1.f;
	target[static_cast<size_t>(AmbienceLayer::Rain)] = 0.4f;
	LayerGains now{};
	now[static_cast<size_t>(AmbienceLayer::Meadow)] = 0.6f;
	now = towards(now, target, LAYER_FADE_S / 2.f);
	CHECK(layer(now, AmbienceLayer::Night) == doctest::Approx(0.5f));
	CHECK(layer(now, AmbienceLayer::Meadow) == doctest::Approx(0.1f));
	CHECK(layer(now, AmbienceLayer::Rain) == doctest::Approx(0.4f));
	now = towards(now, target, LAYER_FADE_S);
	CHECK(now == target);
}

TEST_CASE("map-music: the map's track from its line, the default by kind without one, silence for none") {
	MapHeader header;
	CHECK(musicTrack(header, false) == REGION_TRACK);
	CHECK(musicTrack(header, true) == INDOOR_TRACK);
	const MapHeader read = readMapHeader("region test\nmusic baltic_1\n", "region");
	CHECK(musicTrack(read, false) == "media/sounds/music/baltic_1.ogg");
	const MapHeader none = readMapHeader("region test\nmusic none\n", "region");
	CHECK(musicTrack(none, false).empty());
	// An indoor map with no line of its own: its exit region's track (a house), or its `none`.
	MapHeader house;
	inheritHeader(house, read);
	CHECK(musicTrack(house, true) == "media/sounds/music/baltic_1.ogg");
	MapHeader quiet;
	inheritHeader(quiet, none);
	CHECK(musicTrack(quiet, true).empty());
	CHECK(trackName(musicTrack(read, false)) == "baltic_1");
	CHECK(trackName("") == "none");
}

TEST_CASE("map-music: the shipped maps' tracks, the menu's and the defaults are there") {
	for (const char* track : {MENU_TRACK, REGION_TRACK, INDOOR_TRACK, FALLBACK_TRACK})
		CHECK_MESSAGE(std::filesystem::is_regular_file(track), track);
	int maps = 0;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(CONTENT_DIR "maps")) {
		const std::string file = entry.path().filename().string();
		const bool indoors = file == "indoor.map";
		if (!indoors && file != "region.map")
			continue;
		std::ifstream in(entry.path());
		const std::string text{std::istreambuf_iterator<char>(in), {}};
		const MapHeader header = readMapHeader(text, indoors ? "indoor" : "region");
		const std::string where = entry.path().string();
		CHECK_MESSAGE(header.music.line > 0, where, ": no music line");
		const std::string track = musicTrack(header, indoors);
		CHECK_MESSAGE((track.empty() || std::filesystem::is_regular_file(track)), where, ": ", track);
		CHECK_MESSAGE(track.empty() == where.contains("/test/"), where, ": a test map is silent, a real one not");
		maps++;
	}
	CHECK(maps >= 8);
}

TEST_CASE("nature-ambience: an indoor map's bed from its header, none without a line or in a house") {
	MapHeader header;
	CHECK(ambienceBed(header).empty());
	header.ambience.value = "cave";
	CHECK(ambienceBed(header) == "media/sounds/nature/cave.ogg");
	// `none` reads as empty (map-common): none. A house takes its region's `nature`: outside, not in here.
	CHECK(ambienceBed(readMapHeader("region test\nambience none\n", "region")).empty());
	CHECK(ambienceBed(readMapHeader("region test\nambience nature\n", "region")).empty());
}

TEST_CASE("nature-ambience: every layer's loop is there, every shipped map has its ambience") {
	for (int i = 0; i < AMBIENCE_LAYERS; i++) {
		const std::string file = layerFile(static_cast<AmbienceLayer>(i));
		CHECK_MESSAGE((file.empty() || std::filesystem::is_regular_file(file)), file);
	}
	int maps = 0;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(CONTENT_DIR "maps")) {
		const std::string file = entry.path().filename().string();
		const std::string where = entry.path().string();
		if ((file != "indoor.map" && file != "region.map") || where.contains("/test/"))
			continue;
		std::ifstream in(entry.path());
		const std::string text{std::istreambuf_iterator<char>(in), {}};
		const MapHeader header = readMapHeader(text, file == "indoor.map" ? "indoor" : "region");
		if (file == "indoor.map")
			CHECK_MESSAGE(std::filesystem::is_regular_file(ambienceBed(header)), where);
		else
			CHECK_MESSAGE(header.ambience.value == NATURE_AMBIENCE, where);
		maps++;
	}
	CHECK(maps >= 8);
}

TEST_CASE("nature-ambience: on the shipped maps: the river at the ford at night, the wind on Medvegalis' fort") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	const auto loudest = [&](const char* map, float x, float z, double hour) {
		const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", map), *tables, errors);
		REQUIRE(region);
		AmbienceScene scene = mayNoon();
		scene.minuteOfDay = hour * 60.;
		scene.place = naturePlace(*region, x, z);
		return std::string(loudestLayer(layerGains(scene)));
	};
	CHECK(loudest("pagirys", 312.f, 222.f, 1.) == "river");
	CHECK(loudest("pagirys", 304.f, 222.f, 1.) == "night"); // the crickets, a few steps off
	CHECK(loudest("medvegalis", 182.f, 192.f, 12.) == "wind");
}
