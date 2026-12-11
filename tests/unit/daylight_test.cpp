// The light outdoors (plan outdoor-lighting): the sun's direction, the haze, the sky's gradient.
#include "../../external/doctest/doctest.h"
#include "../../src/world/daylight.h"
#include <cmath>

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
