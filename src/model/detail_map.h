#ifndef DETAIL_MAP_H
#define DETAIL_MAP_H
#include <array>
#include <cstdint>
#include <vector>

class Md3Mesh;

// A building's detail map (plan building-detail-textures; tools/blender/detail_maps.py writes it beside the .md3):
// which tiling picture each face gets from close by, and where on it. No GL.
struct DetailMap {
	static constexpr int LAYERS = 16; // 0: none; the pictures: render/detail.h
	static constexpr std::array PATTERNED = {2, 3, 4, 6, 11}; // those with cells: DETAIL_CELLS in render/detail.cpp
	static constexpr int FLOATS = 11; // a vertex's: u, v (in pictures), the layer, then the texture's coordinates'
									  // change along the picture's u and along its v, then how
									  // far its even face goes: least u, v, most u, v
	// Per layer the joints' colour, 1 when it is a factor on the wall's, the layer's mean brightness in this texture.
	struct Row {
		std::array<float, 4> joint{0.f, 0.f, 0.f, 1.f};
		float mean = 1.f;
		float gain = 1.f; // what keeps the mean brightness the baked picture's
	};
	std::array<Row, LAYERS> rows;
	std::vector<float> corners; // u, v, layer for every triangle corner, in the mesh's order
	std::vector<std::uint8_t> backs; // by triangle: its back can be seen (none: every one's)

	[[nodiscard]] bool closed() const; // most backs are never seen: drawn with them culled
	bool Load(const char fileName[]); // false (and logged): not a readable detail map
};

// Gives each corner's detail to its vertex, FLOATS a vertex: one that faces of different detail share is split (every
// frame's). In a closed mesh a triangle whose back can be seen follows once more, turned round. Empty when the map is
// not this mesh's.
std::vector<float> splitForDetail(Md3Mesh& mesh, const DetailMap& map);

#endif
