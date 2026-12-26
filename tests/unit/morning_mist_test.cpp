// Morning mist (plan morning-mist): its strength by the hour, the same day the same mist, more often in spring and
// autumn, none at noon nor under another forced sky; low in the valleys, thin on the hills, never a wall near the
// party.
#include "../../external/doctest/doctest.h"
#include "../../src/world/calendar.h"
#include "../../src/world/daylight.h"
#include "../../src/world/game_time.h"
#include "../../src/world/weather.h"
#include <array>
#include <cstddef>
#include <optional>

namespace {
constexpr int SEPTEMBER = 256; // a day of the year

GameTime at(int day, double minuteOfDay) {
	GameTime t;
	t.minutes = static_cast<double>(day - 1) * MINUTES_PER_DAY + minuteOfDay;
	return t;
}
} // namespace

TEST_CASE("morning-mist: strongest at sunrise, gone two hours after it, none at noon or in the evening") {
	for (const int day : {10, 80, 172, SEPTEMBER}) {
		const double up = sunrise(day);
		CHECK(mistByHour(day, up) == 1.f);
		CHECK(mistByHour(day, up - 45.) == doctest::Approx(0.5f));
		CHECK(mistByHour(day, up + 90.) == doctest::Approx(0.5f));
		CHECK(mistByHour(day, up + 120.) == 0.f);
		CHECK(mistByHour(day, 12. * 60.) == 0.f);
		CHECK(mistByHour(day, sunset(day)) == 0.f);
		CHECK(mistByHour(day, 0.) == 0.f);
	}
}

TEST_CASE("morning-mist: the same day has the same mist; more mornings in spring and autumn") {
	std::array<int, 4> misty{}, days{};
	for (int day = 1; day <= 365 * 6; day++) {
		CHECK(mistyMorning(day) == mistyMorning(day));
		const auto season = static_cast<std::size_t>(seasonOf(dateOf(day).month));
		days[season]++;
		misty[season] += mistyMorning(day) ? 1 : 0;
	}
	const auto share = [&](Season s) {
		const auto i = static_cast<std::size_t>(s);
		return static_cast<float>(misty[i]) / static_cast<float>(days[i]);
	};
	CHECK(share(Season::Spring) > share(Season::Summer) + 0.1f);
	CHECK(share(Season::Autumn) > share(Season::Summer) + 0.1f);
	CHECK(share(Season::Spring) > share(Season::Winter) + 0.1f);
	CHECK(share(Season::Winter) > 0.05f);
}

TEST_CASE("morning-mist: `mist` forces it, by its hours; any other forced sky has none") {
	const int day = gameDayOf({14, 9, 1250});
	const double up = sunrise(dayOfYear(day));
	CHECK(skyKindNamed("mist") == SkyKind::Mist);
	CHECK(weatherAt(at(day, up), SkyKind::Mist).mist == 1.f);
	CHECK(weatherAt(at(day, up), SkyKind::Mist).clouds == 0.f);
	CHECK(weatherAt(at(day, up + 121.), SkyKind::Mist).mist == 0.f);
	for (int d = 1; d < 60; d++) {
		const double dawn = sunrise(dayOfYear(d));
		CHECK(weatherAt(at(d, dawn), SkyKind::Clear).mist == 0.f);
		if (!mistyMorning(d))
			CHECK(weatherAt(at(d, dawn), std::nullopt).mist == 0.f);
	}
}

TEST_CASE("morning-mist: thick over the water, thin on a hill, clear close by and up in the sky") {
	constexpr float EYE = 1.7f;
	CHECK(mistAt(10.f, EYE, 0.f, MIST_DENSITY) == 0.f); // a blow's reach
	CHECK(mistAt(30.f, EYE, 1.f, MIST_DENSITY) < 0.45f); // where a monster notices the party: it still shows
	CHECK(mistAt(120.f, EYE, 0.f, MIST_DENSITY) > 0.85f);
	CHECK(mistAt(120.f, 30.f, 25.f, MIST_DENSITY) < 0.05f); // from hilltop to hilltop
	CHECK(mistAt(250.f, 30.f, 0.f, MIST_DENSITY) > 0.5f); // down into the valley
	CHECK(mistAt(120.f, EYE, 0.f, 0.f) == 0.f);
	CHECK(
		mistAt(120.f, EYE, EYE, MIST_DENSITY) ==
		doctest::Approx(mistAt(120.f, EYE, EYE + 0.06f, MIST_DENSITY)).epsilon(0.02)
	); // level: no jump
	CHECK(mistToSky(0.f, EYE, MIST_DENSITY) > 0.95f);
	CHECK(mistToSky(1.f, EYE, MIST_DENSITY) < 0.15f);
	CHECK(mistToSky(0.05f, 30.f, MIST_DENSITY) < 0.05f);
	CHECK(mistToSky(0.f, EYE, 0.f) == 0.f);
}

TEST_CASE("morning-mist: it gives the day its density and a pale colour") {
	const int day = gameDayOf({14, 9, 1250});
	const double up = sunrise(dayOfYear(day));
	Daylight light = dayAt(dayOfYear(day), up, 1000.f);
	dimDay(light, cloudsOver(weatherAt(at(day, up), SkyKind::Mist), light));
	CHECK(light.mist == doctest::Approx(MIST_DENSITY));
	CHECK(light.mistColour[0] - light.mistColour[2] < 0.5f * (light.horizon[0] - light.horizon[2]));
	Daylight clear = dayAt(dayOfYear(day), up, 1000.f);
	dimDay(clear, cloudsOver(weatherAt(at(day, up), SkyKind::Clear), clear));
	CHECK(clear.mist == 0.f);
}
