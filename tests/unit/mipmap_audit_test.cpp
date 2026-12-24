// Plan mipmap-audit: the cut-out textures (alphaMode MASK: the card hair of villagers and the drowned) keep their
// coverage in the mipmaps, so the hair does not thin out at a distance. Should a new one fail here, its mips need their
// alpha scaled (textures.cpp's upload).
#include "../../external/doctest/doctest.h"
#include "../../external/stb/stb_image.h"
#include "../../src/model/skinned_mesh.h"
#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace {
constexpr int TILE = 16; // texels: the card region is the tiles of level 0 with a cut texel
constexpr int LAST_LEVEL = 5; // 1024 -> 32 texels: past it the figure is a few pixels high

// Alpha (0..1) and the card region's weight (0..1), a value a texel.
struct Level {
	int width = 0, height = 0;
	std::vector<float> alpha, region;
};

// The next mip level: the box filter of glGenerateMipmap (power-of-two sizes).
Level halved(const Level& in) {
	Level out{in.width / 2, in.height / 2, {}, {}};
	auto box = [&](const std::vector<float>& v) {
		std::vector<float> to;
		to.reserve(static_cast<size_t>(out.width) * static_cast<size_t>(out.height));
		for (int y = 0; y < out.height; y++)
			for (int x = 0; x < out.width; x++) {
				const auto at = static_cast<size_t>(2 * y) * static_cast<size_t>(in.width) + static_cast<size_t>(2 * x);
				const size_t below = at + static_cast<size_t>(in.width);
				to.push_back((v[at] + v[at + 1] + v[below] + v[below + 1]) / 4.f);
			}
		return to;
	};
	out.alpha = box(in.alpha);
	out.region = box(in.region);
	return out;
}

// The share of the card region the alpha test keeps.
float coverage(const Level& level, float cutoff) {
	float kept = 0.f, all = 0.f;
	for (size_t i = 0; i < level.alpha.size(); i++) {
		all += level.region[i];
		if (level.alpha[i] > cutoff)
			kept += level.region[i];
	}
	return all > 0.f ? kept / all : 0.f;
}

Level firstLevel(const std::string& png, float cutoff) {
	Level level;
	int channels = 0;
	unsigned char* pixels = stbi_load(png.c_str(), &level.width, &level.height, &channels, 4);
	REQUIRE_MESSAGE(pixels != nullptr, png);
	const auto count = static_cast<size_t>(level.width) * static_cast<size_t>(level.height);
	level.alpha.resize(count);
	level.region.assign(count, 0.f);
	for (size_t i = 0; i < count; i++)
		level.alpha[i] = static_cast<float>(pixels[i * 4 + 3]) / 255.f;
	stbi_image_free(pixels);
	for (int ty = 0; ty < level.height; ty += TILE)
		for (int tx = 0; tx < level.width; tx += TILE) {
			auto at = [&](int x, int y) {
				return static_cast<size_t>(ty + y) * static_cast<size_t>(level.width) + static_cast<size_t>(tx + x);
			};
			bool cut = false;
			for (int y = 0; y < TILE && !cut; y++)
				for (int x = 0; x < TILE && !cut; x++)
					cut = level.alpha[at(x, y)] <= cutoff;
			if (cut)
				for (int y = 0; y < TILE; y++)
					for (int x = 0; x < TILE; x++)
						level.region[at(x, y)] = 1.f;
		}
	return level;
}
} // namespace

TEST_CASE("mipmap-audit: the cut-out textures do not thin out down their mip levels") {
	namespace fs = std::filesystem;
	int checked = 0;
	for (const auto& entry : fs::recursive_directory_iterator("media/models")) {
		if (entry.path().extension() != ".glb")
			continue;
		SkinnedMesh mesh;
		REQUIRE(mesh.Load(entry.path().string().c_str()));
		if (mesh.alphaCutoff < 0.f)
			continue;
		// media/textures/<the model's folders>/<name>.png
		fs::path png = "media/textures" / entry.path().lexically_relative("media/models");
		png.replace_extension(".png");
		if (!fs::exists(png)) // it wears another model's (horse_harnessed the horse's, plan town-horses): checked there
			continue;
		INFO(png.string());
		Level level = firstLevel(png.string(), mesh.alphaCutoff);
		const float full = coverage(level, mesh.alphaCutoff);
		CHECK(full > 0.f);
		for (int l = 1; l <= LAST_LEVEL; l++) {
			level = halved(level);
			INFO("mip level " << l);
			CHECK(coverage(level, mesh.alphaCutoff) >= 0.95f * full);
		}
		checked++;
	}
	CHECK(checked > 0);
}
