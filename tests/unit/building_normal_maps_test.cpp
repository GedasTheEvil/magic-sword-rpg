// Buildings' normal maps (plan building-normal-maps): how far one shows, and the trial's three maps: beside their
// texture, of its size, a tangent-space map (every normal out of the surface, flat on the whole, some relief in it).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/render/lighting.h"
#include "../../src/render/textures.h"
#include <string>

TEST_CASE("building-normal-maps: a map with a reach is left out where its thing's nearest point is past the end") {
	const Lighting::NormalReach reach{25.f, 40.f};
	CHECK(reach.covers(-3.f)); // the party inside its outline
	CHECK(reach.covers(39.f));
	CHECK_FALSE(reach.covers(40.f));
	CHECK(Lighting::NormalReach{}.covers(1000.f)); // the terrain's and the indoor walls': no end
}

TEST_CASE("building-normal-maps: the trial's maps fit their textures") {
	Paths::enterRootDir();
	for (const char* name : {"izba", "stone_church", "order_wall"}) {
		CAPTURE(name);
		const std::string stem = name;
		const DecodedImage colour = Texture::Decode(Paths::find(MEDIA_DIR "textures/decor", stem + ".png").c_str());
		const DecodedImage map = Texture::Decode(Paths::find(MEDIA_DIR "textures/decor", stem + "_n.png").c_str());
		REQUIRE(colour.pixels != nullptr);
		REQUIRE(map.pixels != nullptr);
		CHECK(map.width == colour.width);
		CHECK(map.height == colour.height);
		REQUIRE(map.components == 3);
		const size_t pixels = static_cast<size_t>(map.width) * static_cast<size_t>(map.height);
		double x = 0., y = 0.;
		size_t into = 0, sloped = 0;
		for (size_t i = 0; i < pixels; i++) {
			const unsigned char* p = map.pixels.get() + 3 * i;
			x += p[0];
			y += p[1];
			into += p[2] <= 128 ? 1 : 0;
			sloped += p[2] < 250 ? 1 : 0;
		}
		CHECK(x / static_cast<double>(pixels) == doctest::Approx(127.5).epsilon(0.02));
		CHECK(y / static_cast<double>(pixels) == doctest::Approx(127.5).epsilon(0.02));
		CHECK(into == 0);
		CHECK(sloped > pixels / 200);
	}
}
