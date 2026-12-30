// The skins' palettes (plan dark-character-screen): text reads on each skin's field, measured against the field.png's
// average colour as painted (WCAG contrast), and on wood-iron's granite buttons; its grid.png is a stone a cell of the
// inventory grid.
#include "../../external/doctest/doctest.h"
#include "../../external/stb/stb_image.h"
#include "../../src/core/paths.h"
#include "../../src/render/ui_draw.h"
#include "../../src/rules/inventory.h"
#include "../../src/world/png_grid.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {

double linear(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }

double luminance(ui::Color c) { return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b); }

double contrast(ui::Color a, ui::Color b) {
	const double la = luminance(a), lb = luminance(b);
	return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// The picture's average colour, 0..1.
ui::Color average(const std::string& path) {
	int w = 0, h = 0, n = 0;
	unsigned char* px = stbi_load(path.c_str(), &w, &h, &n, 3);
	REQUIRE_MESSAGE(px != nullptr, path);
	double sum[3] = {0, 0, 0};
	const size_t count = static_cast<size_t>(w) * static_cast<size_t>(h);
	for (size_t i = 0; i < count; i++)
		for (size_t k = 0; k < 3; k++)
			sum[k] += px[i * 3 + k];
	stbi_image_free(px);
	const auto at = [&](size_t k) { return static_cast<float>(sum[k] / static_cast<double>(count) / 255.0); };
	return {at(0), at(1), at(2)};
}

void checkReads(const ui::Palette& p, const std::string& field) {
	const ui::Color ground = average(field);
	INFO(field);
	CHECK(contrast(p.ink, ground) >= 4.5);
	CHECK(contrast(p.inkDim, ground) >= 3.0);
	CHECK(contrast(p.inkRed, ground) >= 3.0);
	CHECK(contrast(p.inkGreen, ground) >= 3.0);
	CHECK(contrast(p.inkOrange, ground) >= 3.0); // a rank after a promotion (plan skill-info-box)
	CHECK(contrast(p.title, ground) >= 3.0); // the item info box's gold name (plan item-info-box)
}

} // namespace

TEST_CASE("each skin's ink reads on its field") {
	checkReads(ui::BIRCH_PALETTE, MEDIA_DIR "textures/ui/birch/field.png");
	checkReads(ui::DARK_WOOD_PALETTE, MEDIA_DIR "textures/ui/wood-iron/field.png");
}

TEST_CASE("the dark skin's field is dark, birch's light") {
	CHECK(luminance(average(MEDIA_DIR "textures/ui/wood-iron/field.png")) < 0.15);
	CHECK(luminance(average(MEDIA_DIR "textures/ui/birch/field.png")) > 0.6);
}

TEST_CASE("wood-iron's grid picture: 64 px a cell of the inventory grid") {
	int w = 0, h = 0;
	REQUIRE(readPngSize(MEDIA_DIR "textures/ui/wood-iron/grid.png", w, h));
	CHECK(w == GRID_WIDTH * 64);
	CHECK(h == GRID_HEIGHT * 64);
}

TEST_CASE("wood-iron's granite buttons: the ink reads on the grey stone, white on the red") {
	const ui::Color grey = average(MEDIA_DIR "textures/ui/wood-iron/stone.png");
	const ui::Color red = average(MEDIA_DIR "textures/ui/wood-iron/stone-red.png");
	CHECK(contrast(ui::DARK_WOOD_PALETTE.ink, grey) >= 4.5);
	CHECK(contrast(ui::DARK_WOOD_PALETTE.inkDim, grey) >= 3.0);
	CHECK(contrast(ui::ORNAMENT_WHITE, red) >= 4.5);
	CHECK(contrast(ui::LINEN, red) >= 4.5);
}
