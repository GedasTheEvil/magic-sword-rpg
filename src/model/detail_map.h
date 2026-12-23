#ifndef DETAIL_MAP_H
#define DETAIL_MAP_H
#include <array>
#include <vector>

class Md3Mesh;

// A building's detail map (plan building-detail-textures; tools/blender/detail_maps.py writes it beside the .md3):
// which tiling picture each face gets from close by, and where on it. No GL.
struct DetailMap {
	static constexpr int LAYERS = 10; // 0: none; the pictures: render/detail.h
	static constexpr int FLOATS = 7; // a vertex's: u, v (in pictures), the layer, then the texture's coordinates'
									 // change along the picture's u and along its v
	// Per layer the joints' colour, 1 when it is a factor on the wall's, the layer's mean brightness in this texture.
	struct Row {
		std::array<float, 4> joint{0.f, 0.f, 0.f, 1.f};
		float mean = 1.f;
		float gain = 1.f; // what keeps the mean brightness the baked picture's
	};
	std::array<Row, LAYERS> rows;
	std::vector<float> corners; // u, v, layer for every triangle corner, in the mesh's order

	bool Load(const char fileName[]); // false (and logged): not a readable detail map
};

// Gives each corner's detail to its vertex, FLOATS a vertex: one that faces of different detail share is split (every
// frame's). Empty when the map is not this mesh's.
std::vector<float> splitForDetail(Md3Mesh& mesh, const DetailMap& map);

#endif
