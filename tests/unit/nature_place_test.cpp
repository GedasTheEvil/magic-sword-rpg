// Where in nature a point lies (plan nature-ambience, src/world/nature_place.h): the forest round it, a height over the
// land, the waters' and the bog's nearness; region.map's `sound` lines.
#include "../../external/doctest/doctest.h"
#include "../../src/world/nature_place.h"

namespace {
// 256 x 256 m: a wood east of x 128, a flat-topped hill of 20 m round (60, 200).
Region land(const std::string& sounds = "") {
	MapErrors errors("test");
	Region region;
	region.text = parseRegionText("region test\nheights h.png scale 1 base 0\nsurfaces s.png\n" + sounds, errors);
	REQUIRE(errors.empty());
	region.width = region.depth = 128;
	for (int j = 0; j < region.depth; j++)
		for (int i = 0; i < region.width; i++) {
			const float dx = static_cast<float>(i) * CELL_METRES - 60.f,
						dz = static_cast<float>(j) * CELL_METRES - 200.f;
			region.heights.push_back(dx * dx + dz * dz < 30.f * 30.f ? 25.f : 5.f);
			region.surfaces.push_back(i >= 64 ? SurfaceKind::Forest : SurfaceKind::Grass);
		}
	return region;
}
} // namespace

TEST_CASE("nature-ambience: the forest's share grows on the way into the wood") {
	const Region region = land();
	CHECK(naturePlace(region, 60.f, 60.f).forest == doctest::Approx(0.f));
	CHECK(naturePlace(region, 200.f, 60.f).forest == doctest::Approx(1.f));
	float last = 0.f;
	for (float x = 90.f; x < 170.f; x += 5.f) {
		const float share = naturePlace(region, x, 60.f).forest;
		CHECK(share >= last);
		last = share;
	}
	CHECK(last == doctest::Approx(1.f));
}

TEST_CASE("nature-ambience: a hill's top stands in the wind, its foot and the plain do not") {
	const Region region = land();
	CHECK(naturePlace(region, 60.f, 200.f).height == doctest::Approx(1.f));
	CHECK(naturePlace(region, 60.f, 160.f).height == doctest::Approx(0.f));
	CHECK(naturePlace(region, 60.f, 60.f).height == doctest::Approx(0.f));
}

TEST_CASE("nature-ambience: a water is full within its radius, silent WATER_HEARD_M past it, the nearest counts") {
	const Region region = land(
		"sound river 20 0 radius 6 path 20,100;80,100\nsound lake 200 200 radius 20\n"
		"sound bog 20 220 radius 10\nsound bog 200 40 radius 10\n"
	);
	CHECK(naturePlace(region, 24.f, 50.f).river == doctest::Approx(1.f));
	CHECK(naturePlace(region, 50.f, 104.f).river == doctest::Approx(1.f));
	CHECK(naturePlace(region, 20.f + 6.f + WATER_HEARD_M / 2.f, 0.f).river == doctest::Approx(0.25f));
	CHECK(naturePlace(region, 20.f + 6.f + WATER_HEARD_M, 0.f).river == doctest::Approx(0.f));
	CHECK(naturePlace(region, 200.f, 185.f).lake == doctest::Approx(1.f));
	CHECK(naturePlace(region, 200.f, 185.f).river == doctest::Approx(0.f));
	CHECK(naturePlace(region, 20.f, 220.f).bog == doctest::Approx(1.f));
	CHECK(naturePlace(region, 205.f, 40.f).bog == doctest::Approx(1.f));
}

TEST_CASE("nature-ambience: a wrong sound line is an error on it") {
	for (const char* line :
		 {"sound sea 1 1", "sound river 1", "sound lake 1 1 radius -2", "sound river 1 1 path 3;4"}) {
		MapErrors errors("test");
		const RegionText text = parseRegionText(
			"region test\nheights h.png scale 1 base 0\nsurfaces s.png\n" + std::string(line) + "\n",
			errors
		);
		CHECK_MESSAGE(errors.all().size() == 1, line);
		CHECK(text.sounds.empty());
	}
}
