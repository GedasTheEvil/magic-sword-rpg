#include "bc5.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>

namespace {

using Channel = std::vector<std::uint8_t>;

// One channel's 4 x 4 texels: the highest and lowest value, then 3 bits a texel into the 8 even steps between them.
void encodeBlock(const std::array<std::uint8_t, 16>& v, std::uint8_t* out) {
	const auto [lo, hi] = std::ranges::minmax(v);
	out[0] = hi;
	out[1] = lo;
	std::uint64_t bits = 0;
	if (hi > lo) {
		const int range = hi - lo;
		for (size_t i = 0; i < 16; i++) {
			const int step = ((hi - v[i]) * 7 + range / 2) / range; // 0: the highest, 7: the lowest
			const int index = step == 0 ? 0 : step == 7 ? 1 : step + 1;
			bits |= static_cast<std::uint64_t>(index) << (3 * i);
		}
	}
	for (size_t i = 0; i < 6; i++)
		out[2 + i] = static_cast<std::uint8_t>(bits >> (8 * i));
}

float decodeBlock(const std::uint8_t* block, size_t texel) {
	std::uint64_t bits = 0;
	for (size_t i = 0; i < 6; i++)
		bits |= static_cast<std::uint64_t>(block[2 + i]) << (8 * i);
	const auto index = static_cast<int>(bits >> (3 * texel) & 7U);
	const float hi = block[0], lo = block[1];
	const int step = index == 0 ? 0 : index == 1 ? 7 : index - 1;
	return hi + (lo - hi) * static_cast<float>(step) / 7.f;
}

// The next mip level: the mean of each 2 x 2 (of 2 along a side that is 1 already).
Channel halved(const Channel& in, int width, int height) {
	const int w = std::max(width / 2, 1), h = std::max(height / 2, 1);
	const int dx = width > 1 ? 1 : 0, dy = height > 1 ? 1 : 0;
	Channel out;
	out.reserve(static_cast<size_t>(w) * static_cast<size_t>(h));
	const auto at = [&](int x, int y) {
		return int{in[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)]};
	};
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			const int x0 = x * (1 + dx), y0 = y * (1 + dy);
			out.push_back(
				static_cast<std::uint8_t>(
					(at(x0, y0) + at(x0 + dx, y0) + at(x0, y0 + dy) + at(x0 + dx, y0 + dy) + 2) / 4
				)
			);
		}
	return out;
}

Bc5::Level encodeLevel(const std::vector<Channel>& channels, int width, int height) {
	Bc5::Level level{width, height, {}};
	const int across = (width + 3) / 4, down = (height + 3) / 4;
	level.blocks.resize(static_cast<size_t>(across) * static_cast<size_t>(down) * 8 * channels.size());
	std::uint8_t* out = level.blocks.data();
	std::array<std::uint8_t, 16> v{};
	for (int by = 0; by < down; by++)
		for (int bx = 0; bx < across; bx++)
			for (const Channel& c : channels) {
				for (int i = 0; i < 16; i++) {
					const int x = std::min(4 * bx + i % 4, width - 1), y = std::min(4 * by + i / 4, height - 1);
					v[static_cast<size_t>(i)] =
						c[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
				}
				encodeBlock(v, out);
				out += 8;
			}
	return level;
}

} // namespace

std::vector<Bc5::Level> Bc5::encode(const std::uint8_t* pixels, int width, int height, int components, int kept) {
	std::vector<Level> levels;
	if (width <= 0 || height <= 0 || !std::has_single_bit(static_cast<unsigned>(width)) ||
		!std::has_single_bit(static_cast<unsigned>(height)))
		return levels;
	const size_t count = static_cast<size_t>(width) * static_cast<size_t>(height);
	std::vector<Channel> channels(static_cast<size_t>(kept), Channel(count));
	for (size_t i = 0; i < count; i++)
		for (size_t c = 0; c < channels.size(); c++)
			channels[c][i] = pixels[i * static_cast<size_t>(components) + c];
	for (;;) {
		levels.push_back(encodeLevel(channels, width, height));
		if (width == 1 && height == 1)
			return levels;
		for (Channel& c : channels)
			c = halved(c, width, height);
		width = std::max(width / 2, 1);
		height = std::max(height / 2, 1);
	}
}

Bc5::Texel Bc5::decode(const Level& level, int x, int y) {
	const int across = (level.width + 3) / 4;
	const std::uint8_t* block = level.blocks.data() + static_cast<size_t>(y / 4 * across + x / 4) * 16;
	const auto texel = static_cast<size_t>(y % 4 * 4 + x % 4);
	return {decodeBlock(block, texel), decodeBlock(block + 8, texel)};
}
