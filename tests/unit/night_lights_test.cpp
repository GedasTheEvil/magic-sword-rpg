// The lights of the night (plan night-lights): the party's lantern by the sun, none under Torchlight; the houses'
// windows by the dusk, their bedtimes and their kind; the fires stronger in the dark; every people's houses have panes
// to light.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/detail_map.h"
#include "../../src/world/daylight.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/night_lights.h"
#include "../../src/world/tables.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace {
constexpr int SEPTEMBER = 256; // a day of the year: dark by 22:00
Daylight at(double hour) { return dayAt(SEPTEMBER, hour * 60., 1000.f); }
} // namespace

TEST_CASE("night-lights: the lantern is out at noon, coming on at dusk, full at midnight") {
	CHECK(lanternOf(at(13.), false) == 0.f);
	float before = 0.f;
	for (double hour = 17.; hour <= 21.; hour += 0.25) {
		const float now = lanternOf(at(hour), false);
		CHECK(now >= before);
		before = now;
	}
	CHECK(before == 1.f);
	CHECK(lanternOf(at(0.), false) == 1.f);
	Daylight sunset = at(18.);
	sunset.sunAt = sunDirection(270.f, -3.f);
	CHECK(lanternOf(sunset, false) == doctest::Approx(0.5f));
}

TEST_CASE("night-lights: Torchlight takes the lantern's place") { CHECK(lanternOf(at(0.), true) == 0.f); }

TEST_CASE("night-lights: windows are dark by day, lit in the evening, the homes dark in the small hours") {
	for (std::uint32_t house = 0; house < 40; house++) {
		const std::uint32_t seed = houseSeed(static_cast<float>(house) * 7.3f, 100.f);
		CHECK(windowGlow(WindowLight::Home, seed, at(13.)) == 0.f);
		CHECK(windowGlow(WindowLight::Home, seed, at(22.)) == 1.f);
		CHECK(windowGlow(WindowLight::Home, seed, at(2.5)) == 0.f);
		CHECK(windowGlow(WindowLight::Late, seed, at(2.5)) == 1.f);
		CHECK(windowGlow(WindowLight::Dim, seed, at(2.5)) > 0.f);
		CHECK(windowGlow(WindowLight::Dim, seed, at(2.5)) < 0.6f);
		CHECK(windowGlow(WindowLight::Dark, seed, at(22.)) == 0.f);
	}
}

TEST_CASE("night-lights: the homes do not all go to bed at once") {
	int lit = 0;
	for (std::uint32_t house = 0; house < 100; house++)
		lit += windowGlow(WindowLight::Home, houseSeed(static_cast<float>(house) * 9.1f, 41.f), at(23.5)) > 0.5f ? 1
																												 : 0;
	CHECK(lit > 25);
	CHECK(lit < 75);
}

TEST_CASE("night-lights: a fire's light grows in the dark alone") {
	CHECK(fireAtNight(at(13.)).strength == 1.f);
	CHECK(fireAtNight(at(13.)).reach == 1.f);
	CHECK(fireAtNight(at(0.)).strength > 1.2f);
	CHECK(fireAtNight(at(0.)).reach > 1.2f);
}

TEST_CASE("night-lights: the houses of every people are lit, and a lit building has panes that glow") {
	std::vector<std::string> errors;
	const std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
	REQUIRE(loaded);
	const Tables& tables = *loaded;
	for (const char* id :
		 {"log_house",
		  "log_house_small",
		  "tavern",
		  "chief_hall",
		  "timber_frame_house",
		  "merchant_house",
		  "order_convent",
		  "izba",
		  "izba_long",
		  "kremlin_terem"}) {
		CAPTURE(id);
		REQUIRE(tables.decorRow(id) != nullptr);
		CHECK(tables.decorRow(id)->windows != WindowLight::Dark);
	}
	int lit = 0;
	for (const DecorRow& row : tables.decor) {
		if (row.windows == WindowLight::Dark)
			continue;
		CAPTURE(row.id);
		lit++;
		DetailMap map;
		REQUIRE(map.Load(Paths::find(MEDIA_DIR "models/decor", row.model + ".detail").c_str()));
		int panes = 0;
		for (std::size_t i = 0; i < map.corners.size(); i += 3)
			panes += map.corners[i + 2] == 0.f && map.corners[i] > 0.f ? 1 : 0;
		CHECK(panes >= 6);
	}
	CHECK(lit > 30);
}
