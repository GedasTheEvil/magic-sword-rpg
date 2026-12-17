// The weather (plan weather-sunlight): the sky state by the date and hour, the clouds' cover of the sun and the
// sunlight they leave, the overcast, the glare by the view's angle and the sun's height.
#include "../../external/doctest/doctest.h"
#include "../../src/world/calendar.h"
#include "../../src/world/daylight.h"
#include "../../src/world/game_time.h"
#include "../../src/world/weather.h"
#include <array>

namespace {
GameTime at(int day, int minuteOfDay) {
	GameTime t;
	t.minutes = static_cast<double>(day - 1) * MINUTES_PER_DAY + minuteOfDay;
	return t;
}
} // namespace

TEST_CASE("skyKindNamed: the four skies") {
	CHECK(skyKindNamed("clear") == SkyKind::Clear);
	CHECK(skyKindNamed("few") == SkyKind::Few);
	CHECK(skyKindNamed("cloudy") == SkyKind::Cloudy);
	CHECK(skyKindNamed("overcast") == SkyKind::Overcast);
	CHECK(skyKindNamed("rain") == SkyKind::Rain);
	CHECK(skyKindNamed("snow") == SkyKind::Snow);
	CHECK_FALSE(skyKindNamed("hail"));
}

TEST_CASE("skyKindAt: the same day and hour give the same sky; blue most days, overcast the rarest") {
	CHECK(skyKindAt(12, 3) == skyKindAt(12, 3));
	std::array<int, 6> count{};
	for (int day = 1; day <= 500; day++)
		for (int block = 0; block < 24 / WEATHER_BLOCK_HOURS; block++)
			count[static_cast<size_t>(skyKindAt(day, block))]++;
	const int all = 500 * 24 / WEATHER_BLOCK_HOURS;
	CHECK(count[0] == doctest::Approx(all * 0.35).epsilon(0.1));
	CHECK(count[1] == doctest::Approx(all * 0.35).epsilon(0.1));
	CHECK(count[2] == doctest::Approx(all * 0.2).epsilon(0.1));
	// The overcast hours, RAIN_SHARE of them falling (plan rain).
	const int grey = count[3] + count[4] + count[5];
	CHECK(grey == doctest::Approx(all * 0.1).epsilon(0.15));
	CHECK(count[4] + count[5] == doctest::Approx(grey * RAIN_SHARE).epsilon(0.15));
}

TEST_CASE("weatherAt: a forced sky; the hashed one the same for the same time, faded in from the block before") {
	CHECK(weatherAt(at(3, 600), SkyKind::Clear).clouds == 0.f);
	CHECK(weatherAt(at(3, 600), SkyKind::Few).clouds > 0.f);
	CHECK(weatherAt(at(3, 600), SkyKind::Overcast).overcast == 1.f);
	CHECK(weatherAt(at(3, 600), SkyKind::Cloudy).overcast == 0.f);
	const Weather a = weatherAt(at(7, 800), std::nullopt), b = weatherAt(at(7, 800), std::nullopt);
	CHECK(a.clouds == b.clouds);
	CHECK(a.overcast == b.overcast);
	CHECK(a.windDeg == b.windDeg);
	// Find a block whose sky differs from the one before: halfway through the fade, halfway between.
	for (int day = 1; day < 50; day++)
		for (int block = 1; block < 8; block++) {
			if (skyKindAt(day, block) == skyKindAt(day, block - 1))
				continue;
			const int start = block * WEATHER_BLOCK_HOURS * 60;
			const float before = weatherAt(at(day, start - 1), std::nullopt).clouds;
			const float after = weatherAt(at(day, start + 60), std::nullopt).clouds;
			const float half = weatherAt(at(day, start + 5), std::nullopt).clouds;
			CHECK(half == doctest::Approx((before + after) / 2.f));
			return;
		}
	FAIL("no change of sky found");
}

TEST_CASE("sunCover: a puff over the sun covers it, one off it does not; the soft edge between") {
	const Float3 sun = sunDirection(200.f, 40.f);
	Puff over;
	over.at = sun;
	over.radiusDeg = 10.f;
	over.alpha = 1.f;
	CHECK(sunCover({over}, sun) == doctest::Approx(1.f));
	Puff off = over;
	off.at = sunDirection(200.f, 60.f); // 20 degrees away
	CHECK(sunCover({off}, sun) == 0.f);
	Puff edge = over;
	edge.at = sunDirection(200.f, 48.f); // 8 degrees: inside the radius, in the soft rim
	const float rim = sunCover({edge}, sun);
	CHECK(rim > 0.f);
	CHECK(rim < 1.f);
	CHECK(sunCover({off, over}, sun) == doctest::Approx(1.f)); // the largest wins
	over.alpha = 0.5f;
	CHECK(sunCover({over}, sun) == doctest::Approx(0.5f));
}

TEST_CASE("sunlightOf: 1 - 0.7 * cover; overcast 0.3") {
	CHECK(sunlightOf(0.f, 0.f) == 1.f);
	CHECK(sunlightOf(1.f, 0.f) == doctest::Approx(0.3f));
	CHECK(sunlightOf(0.5f, 0.f) == doctest::Approx(0.65f));
	CHECK(sunlightOf(0.f, 1.f) == doctest::Approx(0.3f));
}

TEST_CASE("cloudsOver: a clear sky has no puffs and full sun; overcast none either, the sun dimmed, the sky grey") {
	const Daylight fair = fairDay(1000.f);
	const Clouds clear = cloudsOver(weatherAt(at(1, FAIR_MINUTE), SkyKind::Clear), fair);
	CHECK(clear.puffs.empty());
	CHECK(clear.sunlight == 1.f);
	const Clouds few = cloudsOver(weatherAt(at(1, FAIR_MINUTE), SkyKind::Few), fair);
	CHECK_FALSE(few.puffs.empty());
	const Clouds grey = cloudsOver(weatherAt(at(1, FAIR_MINUTE), SkyKind::Overcast), fair);
	for (const Puff& p : grey.puffs)
		CHECK(p.alpha == 0.f);
	CHECK(grey.sunlight == doctest::Approx(0.3f));
	Daylight day = fair;
	dimDay(day, grey);
	CHECK(day.sun[0] == doctest::Approx(fair.sun[0] * 0.3f));
	CHECK(day.ambient == fair.ambient);
	CHECK(day.zenith[2] - day.zenith[0] < fair.zenith[2] - fair.zenith[0]); // the blue gone grey
	CHECK(day.fogStart < fair.fogStart);
	CHECK(glareLeft(grey) == 0.f);
	CHECK(glareLeft(clear) == 1.f);
}

TEST_CASE("puffsOf: the clouds drift with the wind") {
	Weather w = weatherAt(at(4, 600), SkyKind::Few);
	const std::vector<Puff> now = puffsOf(w);
	w.drift += 5.f;
	const std::vector<Puff> later = puffsOf(w);
	REQUIRE(now.size() == later.size());
	CHECK(now[0].at != later[0].at);
}

TEST_CASE("glareOf: full looking at a high sun, none beyond the angle or under the horizon, weak when low") {
	CHECK(glareOf(0.f, 0.8f) == doctest::Approx(GLARE_MAX));
	CHECK(glareOf(GLARE_ANGLE_DEG, 0.8f) == 0.f);
	CHECK(glareOf(60.f, 0.8f) == 0.f);
	CHECK(glareOf(10.f, 0.8f) < glareOf(5.f, 0.8f));
	CHECK(glareOf(15.f, 0.8f) < GLARE_MAX / 2.f); // steep: a little off, a haze
	CHECK(glareOf(0.f, 0.f) == 0.f);
	CHECK(glareOf(0.f, -0.2f) == 0.f);
	CHECK(glareOf(0.f, 0.05f) < GLARE_MAX / 4.f); // dawn and dusk
}

TEST_CASE("rain and snow (plan rain): only from an overcast sky; snow only in winter, rain only out of it") {
	int rain = 0, snow = 0;
	for (int day = 1; day <= 2 * DAYS_PER_YEAR; day++) {
		const bool winter = seasonOf(dateOf(day).month) == Season::Winter;
		for (int block = 0; block < 24 / WEATHER_BLOCK_HOURS; block++) {
			const SkyKind k = skyKindAt(day, block);
			if (k == SkyKind::Snow) {
				CHECK(winter);
				snow++;
			}
			if (k == SkyKind::Rain) {
				CHECK_FALSE(winter);
				rain++;
			}
		}
		for (int minute = 0; minute < MINUTES_PER_DAY; minute += 37) {
			const Weather w = weatherAt(at(day, minute), std::nullopt);
			if (w.falling > 0.f) {
				CHECK(w.overcast > 0.f);
				CHECK(w.snow == winter);
			}
		}
	}
	CHECK(rain > 0);
	CHECK(snow > 0);
}

TEST_CASE("weatherAt: forced rain and snow fall from a full overcast; the haze nearer while they fall") {
	const Weather rain = weatherAt(at(3, 600), SkyKind::Rain), snow = weatherAt(at(3, 600), SkyKind::Snow);
	CHECK(rain.falling == 1.f);
	CHECK(rain.overcast == 1.f);
	CHECK_FALSE(rain.snow);
	CHECK(snow.falling == 1.f);
	CHECK(snow.snow);
	CHECK(weatherAt(at(3, 600), SkyKind::Overcast).falling == 0.f);
	const Daylight fair = fairDay(1000.f);
	Daylight grey = fair, wet = fair;
	dimDay(grey, cloudsOver(weatherAt(at(1, FAIR_MINUTE), SkyKind::Overcast), fair));
	dimDay(wet, cloudsOver(rain, fair));
	CHECK(wet.fogStart < grey.fogStart);
}
