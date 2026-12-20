// The soundscape's choices (plan soundscape, src/rules/soundscape_mix.h): a placed sound's gain and pan by distance and
// bearing, the ambience layers' gains, the map's track and bed.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/soundscape_mix.h"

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

TEST_CASE("soundscape: the map's track and bed from its header, none without a line") {
	MapHeader header;
	CHECK(musicTrack(header).empty());
	CHECK(ambienceBed(header).empty());
	header.music.value = "medieval_1";
	header.ambience.value = "cave";
	CHECK(musicTrack(header) == "media/sounds/music/medieval_1.ogg");
	CHECK(ambienceBed(header) == "media/sounds/nature/cave.wav");
	// `none` reads as empty (map-common): none.
	const MapHeader none = readMapHeader("region test\nmusic none\nambience none\n", "region");
	CHECK(musicTrack(none).empty());
	CHECK(ambienceBed(none).empty());
	const MapHeader read = readMapHeader("region test\nmusic baltic_1\n", "region");
	CHECK(musicTrack(read) == "media/sounds/music/baltic_1.ogg");
}
