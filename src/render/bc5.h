#ifndef BC5_H
#define BC5_H
#include <cstdint>
#include <vector>

// Two-channel block compression (BC5, GL's RGTC2) of a tangent-space normal map (plan building-normal-maps): x and y,
// a byte a texel instead of four; the shader works z out. No GL: it runs on the loading threads.
namespace Bc5 {
struct Level {
	int width = 0, height = 0; // texels
	std::vector<std::uint8_t> blocks; // 16 bytes for each 4 x 4 texels
};
// Level 0 and its mipmaps down to 1 x 1 of `components` (3 or 4) bytes a pixel, the first two of them kept. Empty when
// a side is not a power of two.
// kept 1 (BC4, GL's RGTC1): the first alone, 8 bytes a block.
std::vector<Level> encode(const std::uint8_t* pixels, int width, int height, int components, int kept = 2);
// Texel (x, y) of a level: x and y of its normal, 0 to 255 (the tests').
struct Texel {
	float x = 0.f, y = 0.f;
};
Texel decode(const Level& level, int x, int y);
} // namespace Bc5

#endif
