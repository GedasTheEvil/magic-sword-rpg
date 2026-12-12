#ifndef PNG_GRID_H
#define PNG_GRID_H

#include <cstdint>
#include <string>
#include <vector>

// The region maps' pictures read as grids of numbers (plan map-outdoor), no GL: row 0 is the image's top row (north),
// column 0 its left (west).
template <typename T> struct PngGrid {
	int width = 0, height = 0;
	std::vector<T> cells; // row by row, width * height
	std::string error; // empty when read
	[[nodiscard]] T at(int x, int y) const {
		return cells[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
	}
};

// A 16-bit grey PNG (the heights): each pixel's grey, 0..65535. Another kind of PNG is an error.
PngGrid<std::uint16_t> readGrey16Png(const std::string& path);

// An indexed PNG (the surfaces): each pixel's palette index, not its colour. 1, 2, 4 or 8 bits, not interlaced.
// Another kind of PNG is an error.
PngGrid<std::uint8_t> readIndexedPng(const std::string& path);

// Any PNG's alpha, 0..255 (255 everywhere without an alpha channel): the item pictures' shapes, for picking an item
// on the paper doll by the pixel under the pointer (plan inventory-screen).
PngGrid<std::uint8_t> readPngAlpha(const std::string& path);

// A PNG's size in pixels, any kind; false when it cannot be read.
bool readPngSize(const std::string& path, int& width, int& height);

#endif
