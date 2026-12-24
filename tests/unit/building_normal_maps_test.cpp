// Buildings' normal maps (plan building-normal-maps): how far one shows, its block compression, and the shipped maps:
// of their texture's size, a tangent-space map (every normal out of the surface, flat on the whole, some relief).
// That every building has one: tools/media_check.py.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/render/bc5.h"
#include "../../src/render/lighting.h"
#include "../../src/render/textures.h"
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

TEST_CASE("building-normal-maps: a map with a reach is left out where its thing's nearest point is past the end") {
	const Lighting::NormalReach reach{25.f, 40.f};
	CHECK(reach.covers(-3.f)); // the party inside its outline
	CHECK(reach.covers(39.f));
	CHECK_FALSE(reach.covers(40.f));
	CHECK(Lighting::NormalReach{}.covers(1000.f)); // the terrain's and the indoor walls': no end
}

TEST_CASE("building-normal-maps: BC5 keeps x and y, a flat map to the bit, in a quarter of the bytes") {
	constexpr int SIDE = 16;
	std::vector<std::uint8_t> flat, slopes;
	for (int y = 0; y < SIDE; y++)
		for (int x = 0; x < SIDE; x++) {
			flat.insert(flat.end(), {128, 128, 255});
			slopes.insert(
				slopes.end(),
				{static_cast<std::uint8_t>(100 + 4 * x), static_cast<std::uint8_t>(200 - 3 * y), 9}
			);
		}
	const std::vector<Bc5::Level> even = Bc5::encode(flat.data(), SIDE, SIDE, 3);
	REQUIRE(even.size() == 5); // 16, 8, 4, 2, 1
	CHECK(even[0].blocks.size() == SIDE * SIDE);
	CHECK(even[4].width == 1);
	CHECK(even[4].blocks.size() == 16);
	for (const Bc5::Level& level : even)
		for (int y = 0; y < level.height; y++)
			for (int x = 0; x < level.width; x++) {
				CHECK(Bc5::decode(level, x, y).x == 128.f);
				CHECK(Bc5::decode(level, x, y).y == 128.f);
			}
	const std::vector<Bc5::Level> ramp = Bc5::encode(slopes.data(), SIDE, SIDE, 3);
	for (int y = 0; y < SIDE; y++)
		for (int x = 0; x < SIDE; x++) {
			const Bc5::Texel t = Bc5::decode(ramp[0], x, y);
			CHECK(std::abs(t.x - static_cast<float>(100 + 4 * x)) <= 1.f);
			CHECK(std::abs(t.y - static_cast<float>(200 - 3 * y)) <= 1.f);
		}
	const Bc5::Texel corner = Bc5::decode(ramp[1], 0, 0); // the mean of the first 2 x 2
	CHECK(corner.x == doctest::Approx(102.f).epsilon(0.02));
	CHECK(corner.y == doctest::Approx(198.5f).epsilon(0.02));
	CHECK(Bc5::encode(flat.data(), 12, 16, 3).empty()); // no mipmaps for such a side
}

TEST_CASE("building-normal-maps: the shipped maps fit their textures") {
	Paths::enterRootDir();
	int maps = 0;
	for (const auto& file : std::filesystem::recursive_directory_iterator(MEDIA_DIR "textures/decor")) {
		const std::string path = file.path().string();
		if (!path.ends_with("_n.png"))
			continue;
		CAPTURE(path);
		maps++;
		const DecodedImage colour = Texture::Decode((path.substr(0, path.size() - 6) + ".png").c_str());
		const DecodedImage map = Texture::Decode(path.c_str(), nullptr, TexFilter::Relief);
		REQUIRE(colour.pixels != nullptr);
		REQUIRE(map.pixels != nullptr);
		CHECK(map.width == colour.width);
		CHECK(map.height == colour.height);
		CHECK_FALSE(map.relief.empty());
		REQUIRE(map.components == 3);
		const size_t pixels = static_cast<size_t>(map.width) * static_cast<size_t>(map.height);
		double x = 0., y = 0.;
		size_t into = 0, sloped = 0;
		for (size_t i = 0; i < pixels; i++) {
			const unsigned char* p = map.pixels.get() + 3 * i;
			x += p[0];
			y += p[1];
			into += p[2] <= 128 ? 1 : 0;
			sloped += p[2] < 253 ? 1 : 0;
		}
		// No tilt over all (a wrong colour space gives 188). The tithe barn's 5 % is right: both slopes of its big roof
		// lie the same way round in the picture, every tile on them tilted to its lip.
		CHECK(x / static_cast<double>(pixels) == doctest::Approx(127.5).epsilon(0.06));
		CHECK(y / static_cast<double>(pixels) == doctest::Approx(127.5).epsilon(0.06));
		CHECK(into * 1000 < pixels); // a tile's lip may stand nearly square to its slope
		CHECK(sloped > pixels / 200);
	}
	CHECK(maps >= 39);
}
