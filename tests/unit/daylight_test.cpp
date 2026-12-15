// The light outdoors (plan outdoor-lighting): the sun's direction, the haze, the sky's gradient; by the hour (plan
// time-of-day): the colours at dawn, noon, dusk and night; the sun's path by the date (plan calendar).
#include "../../external/doctest/doctest.h"
#include "../../src/world/calendar.h"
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

// About the spring equinox (20 March): the sun up about 12 hours, its noon at 55 degrees north 34 degrees high.
constexpr int EQUINOX = 78;

TEST_CASE("calendar: the sun rises in the east, stands south at its noon, sets in the west") {
	const double rise = sunrise(EQUINOX), noon = solarNoon(EQUINOX), set = sunset(EQUINOX);
	const Float3 up = dayAt(EQUINOX, rise, FAR).sunAt;
	CHECK(up[1] == doctest::Approx(-0.0145f).epsilon(0.01)); // its top edge on the horizon
	CHECK(up[0] > 0.99f); // east
	const Float3 high = dayAt(EQUINOX, noon, FAR).sunAt;
	CHECK(high[0] == doctest::Approx(0.f).epsilon(1e-4));
	CHECK(high[2] > 0.5f); // south
	CHECK(sunElevation(EQUINOX, noon) == doctest::Approx(34.f).epsilon(0.03));
	CHECK(sunElevation(EQUINOX, noon) > sunElevation(EQUINOX, noon - 60));
	CHECK(sunElevation(EQUINOX, noon) > sunElevation(EQUINOX, noon + 60));
	const Float3 down = dayAt(EQUINOX, set, FAR).sunAt;
	CHECK(down[0] < -0.99f); // west
	const Daylight midnight = dayAt(EQUINOX, noon - 12 * 60, FAR);
	CHECK(midnight.sunAt[1] < -0.5f); // deep under the north horizon
	CHECK(midnight.sunAt[2] < 0.f);
	CHECK(midnight.moonAt[1] > 0.5f); // the moon high in the south
	CHECK(midnight.sunDir == midnight.moonAt); // the moon's light casts at night
	CHECK(sunAzimuth(EQUINOX, 9 * 60) > 90.f);
	CHECK(sunAzimuth(EQUINOX, 9 * 60) < 180.f);
}

TEST_CASE("calendar: the fixed day is a new game's first day at 14:20, an afternoon sun in the south-west") {
	const Daylight fair = fairDay(FAR);
	const int day = dayOfYear(1);
	CHECK(fair.sunDir == dayAt(day, FAIR_MINUTE, FAR).sunDir);
	CHECK(sunAzimuth(day, FAIR_MINUTE) > 180.f);
	CHECK(sunAzimuth(day, FAIR_MINUTE) < 270.f);
	CHECK(sunElevation(day, FAIR_MINUTE) > 30.f);
	CHECK(fair.sun == Float3{0.95f, 0.88f, 0.74f});
	CHECK(fair.zenith == Float3{0.3f, 0.5f, 0.85f});
}

TEST_CASE("time-of-day: dawn and dusk warm and red at the horizon, noon blue, the night dark blue but not black") {
	const double rise = sunrise(EQUINOX), noon = solarNoon(EQUINOX), set = sunset(EQUINOX);
	const Daylight high = dayAt(EQUINOX, noon, FAR);
	const Daylight dawn = dayAt(EQUINOX, rise + 10, FAR);
	const Daylight dusk = dayAt(EQUINOX, set - 10, FAR);
	const Daylight night = dayAt(EQUINOX, noon - 12 * 60, FAR);
	CHECK(warmth(high.horizon) < 0.f); // pale blue
	CHECK(high.zenith[2] > high.zenith[0]);
	for (const Daylight* low : {&dawn, &dusk}) {
		CHECK(warmth(low->horizon) > 0.3f); // red-orange
		CHECK(warmth(low->sun) > 0.4f); // a warm, low sun
		CHECK(sum(low->sun) < sum(high.sun));
		CHECK(low->sunDir[1] > 0.f);
		CHECK(low->sunDir[1] < 0.2f);
	}
	CHECK(sum(night.ambient) < sum(high.ambient) / 2.f);
	CHECK(sum(night.ambient) > 0.25f); // the terrain near by still shows
	CHECK(night.ambient[2] > night.ambient[0]); // blue
	CHECK(night.zenith[2] > night.zenith[0]);
	CHECK(sum(night.sun) < 0.9f); // the moon, cold and weak
	CHECK(night.sun[2] > night.sun[0]);
	CHECK(night.stars == doctest::Approx(1.f));
	CHECK(high.stars == 0.f);
	CHECK(night.fogStart < high.fogStart); // the dark closes in
}

TEST_CASE("time-of-day: the light changes smoothly through the day, no jump at sunset, at midsummer and midwinter") {
	for (const int day : {EQUINOX, 171, 354}) {
		Daylight before = dayAt(day, 0, FAR);
		for (int m = 1; m <= MINUTES_PER_DAY; m++) {
			const Daylight now = dayAt(day, m, FAR);
			CAPTURE(day);
			CAPTURE(m);
			for (size_t i = 0; i < 3; i++) {
				CHECK(std::abs(now.sun[i] - before.sun[i]) < 0.05f);
				CHECK(std::abs(now.ambient[i] - before.ambient[i]) < 0.02f);
				CHECK(std::abs(now.horizon[i] - before.horizon[i]) < 0.04f);
			}
			before = now;
		}
	}
}
