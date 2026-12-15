// The light outdoors (plan outdoor-lighting): the sun's direction, the haze, the sky's gradient; by the hour (plan
// time-of-day): the sun's path, the colours at dawn, noon, dusk and night.
#include "../../external/doctest/doctest.h"
#include "../../src/world/daylight.h"
#include "../../src/world/game_time.h"
#include <cmath>

namespace {
constexpr float FAR = 1000.f;
float sum(const Float3& c) { return c[0] + c[1] + c[2]; }
float warmth(const Float3& c) { return c[0] - c[2]; } // red over blue
} // namespace

TEST_CASE("sunDirection: compass bearing and height, unit length") {
	const Float3 north = sunDirection(0.f, 0.f);
	CHECK(north[0] == doctest::Approx(0.f).epsilon(1e-5));
	CHECK(north[2] == doctest::Approx(-1.f));
	const Float3 east = sunDirection(90.f, 0.f);
	CHECK(east[0] == doctest::Approx(1.f));
	CHECK(sunDirection(0.f, 90.f)[1] == doctest::Approx(1.f));
	const Float3 d = sunDirection(215.f, 38.f);
	CHECK(std::hypot(d[0], d[1], d[2]) == doctest::Approx(1.f));
	CHECK(d[0] < 0.f); // west
	CHECK(d[2] > 0.f); // south
	CHECK(d[1] > 0.f); // up
}

TEST_CASE("hazeAt: clear before the start, rising towards 1") {
	CHECK(hazeAt(50.f, 100.f, 0.01f) == 0.f);
	CHECK(hazeAt(100.f, 100.f, 0.01f) == 0.f);
	CHECK(hazeAt(200.f, 100.f, 0.01f) == doctest::Approx(1.f - std::exp(-1.f)));
	CHECK(hazeAt(300.f, 100.f, 0.f) == 0.f);
}

TEST_CASE("hazeDensity: the haze reaches the share at the distance") {
	const float k = hazeDensity(120.f, 1000.f, 0.985f);
	CHECK(hazeAt(1000.f, 120.f, k) == doctest::Approx(0.985f));
	CHECK(hazeDensity(100.f, 100.f, 0.5f) == 0.f);
}

TEST_CASE("skyColour: the horizon at and below 0, the zenith straight up") {
	Daylight day;
	day.horizon = {0.8f, 0.8f, 0.8f};
	day.zenith = {0.2f, 0.4f, 1.f};
	CHECK(skyColour(day, 0.f) == day.horizon);
	CHECK(skyColour(day, -0.5f) == day.horizon);
	const Float3 top = skyColour(day, 1.f);
	CHECK(top[2] == doctest::Approx(1.f));
	CHECK(skyColour(day, 0.3f)[2] > 0.8f);
}

TEST_CASE("fairDay: the sun is up, the far clip lost in the haze") {
	const Daylight day = fairDay(1000.f);
	CHECK(day.sunDir[1] > 0.3f);
	CHECK(hazeAt(1000.f, day.fogStart, day.fogDensity) > 0.95f);
	CHECK(hazeAt(day.fogStart, day.fogStart, day.fogDensity) == 0.f);
}

TEST_CASE("time-of-day: the sun rises in the east at 6:00, stands south at noon, sets in the west at 18:00") {
	const Float3 dawn = dayAt(6 * 60, FAR).sunAt;
	CHECK(dawn[1] == doctest::Approx(0.f).epsilon(1e-4)); // on the horizon
	CHECK(dawn[0] == doctest::Approx(1.f)); // east
	const Float3 noon = dayAt(12 * 60, FAR).sunAt;
	CHECK(noon[0] == doctest::Approx(0.f).epsilon(1e-4));
	CHECK(noon[2] > 0.5f); // south
	CHECK(sunElevation(12 * 60) > 40.f); // its highest
	CHECK(sunElevation(12 * 60) > sunElevation(11 * 60));
	CHECK(sunElevation(12 * 60) > sunElevation(13 * 60));
	const Float3 dusk = dayAt(18 * 60, FAR).sunAt;
	CHECK(dusk[1] == doctest::Approx(0.f).epsilon(1e-4));
	CHECK(dusk[0] == doctest::Approx(-1.f)); // west
	const Daylight midnight = dayAt(0, FAR);
	CHECK(midnight.sunAt[1] < -0.6f); // deep under the north horizon
	CHECK(midnight.sunAt[2] < 0.f);
	CHECK(midnight.moonAt[1] > 0.6f); // the moon high in the south
	CHECK(midnight.sunDir == midnight.moonAt); // the moon's light casts at night
	CHECK(sunAzimuth(9 * 60) > 90.f);
	CHECK(sunAzimuth(9 * 60) < 180.f);
}

TEST_CASE("time-of-day: the fixed day is the clock's 14:20, outdoor-lighting's afternoon sun") {
	const Daylight fair = fairDay(FAR);
	const Daylight at = dayAt(FAIR_MINUTE, FAR);
	CHECK(fair.sunDir == at.sunDir);
	CHECK(sunAzimuth(FAIR_MINUTE) == doctest::Approx(215.f));
	CHECK(sunElevation(FAIR_MINUTE) == doctest::Approx(38.f).epsilon(0.01));
	CHECK(fair.sun == Float3{0.95f, 0.88f, 0.74f});
	CHECK(fair.zenith == Float3{0.3f, 0.5f, 0.85f});
}

TEST_CASE("time-of-day: dawn and dusk warm and red at the horizon, noon blue, the night dark blue but not black") {
	const Daylight noon = dayAt(12 * 60, FAR);
	const Daylight dawn = dayAt(6 * 60 + 10, FAR);
	const Daylight dusk = dayAt(17 * 60 + 50, FAR);
	const Daylight night = dayAt(0, FAR);
	CHECK(warmth(noon.horizon) < 0.f); // pale blue
	CHECK(noon.zenith[2] > noon.zenith[0]);
	for (const Daylight* low : {&dawn, &dusk}) {
		CHECK(warmth(low->horizon) > 0.3f); // red-orange
		CHECK(warmth(low->sun) > 0.4f); // a warm, low sun
		CHECK(sum(low->sun) < sum(noon.sun));
		CHECK(low->sunDir[1] > 0.f);
		CHECK(low->sunDir[1] < 0.2f);
	}
	CHECK(sum(night.ambient) < sum(noon.ambient) / 2.f);
	CHECK(sum(night.ambient) > 0.25f); // the terrain near by still shows
	CHECK(night.ambient[2] > night.ambient[0]); // blue
	CHECK(night.zenith[2] > night.zenith[0]);
	CHECK(sum(night.sun) < 0.9f); // the moon, cold and weak
	CHECK(night.sun[2] > night.sun[0]);
	CHECK(night.stars == doctest::Approx(1.f));
	CHECK(noon.stars == 0.f);
	CHECK(night.fogStart < noon.fogStart); // the dark closes in
}

TEST_CASE("time-of-day: the light changes smoothly through the day, no jump at sunset") {
	Daylight before = dayAt(0, FAR);
	for (int m = 1; m <= MINUTES_PER_DAY; m++) {
		const Daylight now = dayAt(m, FAR);
		CAPTURE(m);
		for (size_t i = 0; i < 3; i++) {
			CHECK(std::abs(now.sun[i] - before.sun[i]) < 0.05f);
			CHECK(std::abs(now.ambient[i] - before.ambient[i]) < 0.02f);
			CHECK(std::abs(now.horizon[i] - before.horizon[i]) < 0.04f);
		}
		before = now;
	}
}
