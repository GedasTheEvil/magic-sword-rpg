// The soundscape's choices (plan soundscape, src/rules/soundscape_mix.h): a placed sound's gain and pan by distance and
// bearing, the ambience layers' gains, the map's track and bed.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/soundscape_mix.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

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

TEST_CASE("soundscape: the bed by the hour outdoors, hushed by rain; indoors full; water while the party treads it") {
	AmbienceScene scene{.outdoors = true, .minuteOfDay = 12. * 60.};
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx(1.f));
	scene.minuteOfDay = 2. * 60.;
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx(BED_NIGHT));
	scene.minuteOfDay = 5.5 * 60.; // half way through dawn
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx((1.f + BED_NIGHT) / 2.f));
	scene.minuteOfDay = 20.5 * 60.; // half way through dusk
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx((1.f + BED_NIGHT) / 2.f));
	scene.minuteOfDay = 12. * 60.;
	scene.falling = 1.f;
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx(1.f - BED_RAIN_HUSH));
	scene.outdoors = false;
	CHECK(layer(layerGains(scene), AmbienceLayer::Bed) == doctest::Approx(1.f));

	CHECK(layer(layerGains(scene), AmbienceLayer::Water) == doctest::Approx(0.f));
	scene.tread.water = true;
	CHECK(layer(layerGains(scene), AmbienceLayer::Water) == doctest::Approx(1.f));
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

TEST_CASE("soundscape: the map's ambience bed from its header, none without a line") {
	MapHeader header;
	CHECK(ambienceBed(header).empty());
	header.ambience.value = "cave";
	CHECK(ambienceBed(header) == "media/sounds/nature/cave.wav");
	// `none` reads as empty (map-common): none.
	CHECK(ambienceBed(readMapHeader("region test\nambience none\n", "region")).empty());
}
