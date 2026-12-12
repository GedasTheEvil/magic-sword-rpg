#include "png_grid.h"

#include "../../external/stb/stb_image.h"
#include <array>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>

PngGrid<std::uint16_t> readGrey16Png(const std::string& path) {
	PngGrid<std::uint16_t> grid;
	int width = 0, height = 0, components = 0;
	if (stbi_info(path.c_str(), &width, &height, &components) == 0) {
		grid.error = "cannot read " + path + " (" + stbi_failure_reason() + ")";
		return grid;
	}
	if (components != 1 || stbi_is_16_bit(path.c_str()) == 0) {
		grid.error = path + " is not a 16-bit grey PNG";
		return grid;
	}
	stbi_set_flip_vertically_on_load_thread(0); // per thread, as Texture::Decode sets it: row 0 is the top
	std::unique_ptr<stbi_us, void (*)(void*)> pixels{
		stbi_load_16(path.c_str(), &width, &height, &components, 1),
		stbi_image_free
	};
	if (!pixels) {
		grid.error = "cannot read " + path + " (" + stbi_failure_reason() + ")";
		return grid;
	}
	grid.width = width;
	grid.height = height;
	grid.cells.assign(pixels.get(), pixels.get() + static_cast<size_t>(width) * static_cast<size_t>(height));
	return grid;
}

namespace {

std::uint32_t bigEndian(const unsigned char* p) {
	return (static_cast<std::uint32_t>(p[0]) << 24U) | (static_cast<std::uint32_t>(p[1]) << 16U) |
		   (static_cast<std::uint32_t>(p[2]) << 8U) | static_cast<std::uint32_t>(p[3]);
}

int paeth(int a, int b, int c) {
	const int p = a + b - c;
	const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
	if (pa <= pb && pa <= pc)
		return a;
	return pb <= pc ? b : c;
}

// Undoes the PNG row filters in place (one byte per filter unit: an indexed image), rows of `stride` bytes after
// their filter byte. False on an unknown filter.
bool unfilter(unsigned char* data, int rows, size_t stride) {
	const unsigned char* above = nullptr;
	for (int y = 0; y < rows; y++) {
		unsigned char* row = data + static_cast<size_t>(y) * (stride + 1);
		const int filter = row[0];
		unsigned char* px = row + 1;
		for (size_t i = 0; i < stride; i++) {
			const int a = i > 0 ? px[i - 1] : 0;
			const int b = above != nullptr ? above[i] : 0;
			const int c = i > 0 && above != nullptr ? above[i - 1] : 0;
			int add = 0;
			switch (filter) {
			case 0:
				break;
			case 1:
				add = a;
				break;
			case 2:
				add = b;
				break;
			case 3:
				add = (a + b) / 2;
				break;
			case 4:
				add = paeth(a, b, c);
				break;
			default:
				return false;
			}
			px[i] = static_cast<unsigned char>(px[i] + add);
		}
		above = px;
	}
	return true;
}

} // namespace

PngGrid<std::uint8_t> readIndexedPng(const std::string& path) {
	PngGrid<std::uint8_t> grid;
	std::ifstream in(path, std::ios::binary);
	const std::vector<unsigned char> file{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	constexpr std::array<unsigned char, 8> SIGNATURE = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
	if (!in.good() && !in.eof()) {
		grid.error = "cannot read " + path;
		return grid;
	}
	if (file.size() < 8 || std::memcmp(file.data(), SIGNATURE.data(), SIGNATURE.size()) != 0) {
		grid.error = file.empty() ? "cannot read " + path : path + " is not a PNG";
		return grid;
	}
	int bits = 0, colourType = -1, interlace = 0;
	std::vector<unsigned char> compressed;
	for (size_t at = 8; at + 12 <= file.size();) {
		const size_t length = bigEndian(&file[at]);
		const unsigned char* type = &file[at + 4];
		const unsigned char* data = &file[at + 8];
		if (at + 12 + length > file.size())
			break;
		if (std::memcmp(type, "IHDR", 4) == 0 && length >= 13) {
			grid.width = static_cast<int>(bigEndian(data));
			grid.height = static_cast<int>(bigEndian(data + 4));
			bits = data[8];
			colourType = data[9];
			interlace = data[12];
		} else if (std::memcmp(type, "IDAT", 4) == 0)
			compressed.insert(compressed.end(), data, data + length);
		else if (std::memcmp(type, "IEND", 4) == 0)
			break;
		at += 12 + length;
	}
	if (colourType != 3 || (bits != 1 && bits != 2 && bits != 4 && bits != 8) || interlace != 0 || grid.width <= 0 ||
		grid.height <= 0 || grid.width > 4096 || grid.height > 4096) {
		grid.error = path + " is not an indexed PNG (1 to 8 bits, not interlaced)";
		grid.width = grid.height = 0;
		return grid;
	}
	int size = 0;
	std::unique_ptr<char, void (*)(void*)> raw{
		stbi_zlib_decode_malloc(
			reinterpret_cast<const char*>(compressed.data()),
			static_cast<int>(compressed.size()),
			&size
		),
		std::free
	};
	const size_t stride = (static_cast<size_t>(grid.width) * static_cast<size_t>(bits) + 7) / 8;
	const size_t need = (stride + 1) * static_cast<size_t>(grid.height);
	auto* bytes = reinterpret_cast<unsigned char*>(raw.get());
	if (!raw || static_cast<size_t>(size) < need || !unfilter(bytes, grid.height, stride)) {
		grid.error = path + " has broken image data";
		grid.width = grid.height = 0;
		return grid;
	}
	grid.cells.resize(static_cast<size_t>(grid.width) * static_cast<size_t>(grid.height));
	const unsigned mask = (1U << static_cast<unsigned>(bits)) - 1U;
	for (int y = 0; y < grid.height; y++) {
		const unsigned char* row = bytes + static_cast<size_t>(y) * (stride + 1) + 1;
		for (int x = 0; x < grid.width; x++) {
			const size_t bit = static_cast<size_t>(x) * static_cast<size_t>(bits);
			const unsigned shift = 8U - static_cast<unsigned>(bits) - static_cast<unsigned>(bit % 8);
			grid.cells[static_cast<size_t>(y) * static_cast<size_t>(grid.width) + static_cast<size_t>(x)] =
				static_cast<std::uint8_t>((row[bit / 8] >> shift) & mask);
		}
	}
	return grid;
}

PngGrid<std::uint8_t> readPngAlpha(const std::string& path) {
	PngGrid<std::uint8_t> grid;
	int width = 0, height = 0, components = 0;
	stbi_set_flip_vertically_on_load_thread(0);
	std::unique_ptr<stbi_uc, void (*)(void*)> pixels{
		stbi_load(path.c_str(), &width, &height, &components, 4),
		stbi_image_free
	};
	if (!pixels) {
		grid.error = "cannot read " + path + " (" + stbi_failure_reason() + ")";
		return grid;
	}
	grid.width = width;
	grid.height = height;
	const size_t count = static_cast<size_t>(width) * static_cast<size_t>(height);
	grid.cells.resize(count);
	for (size_t i = 0; i < count; i++)
		grid.cells[i] = pixels.get()[i * 4 + 3];
	return grid;
}

bool readPngSize(const std::string& path, int& width, int& height) {
	int components = 0;
	return stbi_info(path.c_str(), &width, &height, &components) != 0;
}
