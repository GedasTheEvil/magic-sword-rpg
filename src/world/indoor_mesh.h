#ifndef INDOOR_MESH_H
#define INDOOR_MESH_H

#include <cstdint>
#include <string>
#include <vector>
#include "indoor.h"

// An indoor map's surfaces as triangles (plan map-indoor), built at load: the floors and ceilings (the polygons in
// triangles, on their slopes) and the walls (each sector's edges, less the openings into the sectors it joins).
// GL-free: the game uploads them (src/game/indoor_view.h), the tests count them.
//
// Texture coordinates in world metres: a texture covers TEXTURE_METRES a side (a `wall` line scales and shifts its
// edge's). On a floor or ceiling u runs east and v north, on a wall u along the edge (to the right seen from inside)
// and v up. Every triangle's front face (anticlockwise, GL's default) looks into its sector, so the walls of two
// sectors back to back are drawn with back faces culled.

// A piece of wall on one edge: from lo to hi at the edge's start (0) and end (1).
struct WallPiece {
	float lo0 = 0.f, hi0 = 0.f, lo1 = 0.f, hi1 = 0.f;
};

// The wall left on sector s's edge e (seen from inside s) once the openings into the sectors that join it there are
// cut out: an opening runs from the higher of the two floors to the lower of the two ceilings. Bottom to top.
std::vector<WallPiece> wallPieces(const IndoorMap& map, size_t s, size_t e);

// The triangles of one texture: vertices of VERTEX_FLOATS floats (position, normal, texture coordinate), indices three
// to a triangle.
struct SurfaceMesh {
	static constexpr int VERTEX_FLOATS = 8;
	std::string texture; // a textures.tsv row
	std::vector<float> vertices;
	std::vector<std::uint32_t> indices;
	[[nodiscard]] size_t triangles() const { return indices.size() / 3; }
};

// The mesh's parts (plan map-movers): the moving one is what a mover changes, its sectors' floors and ceilings and the
// walls on their edges and on the edges joining them, rebuilt as they move; the still one is the rest, built once.
enum class MeshPart : std::uint8_t { All, Still, Moving };

// One mesh per texture the map uses (in the part), in its order of first use. The map is a checked one
// (checkIndoor). The wall pieces on an edge joining a sector whose ceiling moves (a door's faces) hang from the door:
// their texture moves with it.
std::vector<SurfaceMesh> buildIndoorMesh(const IndoorMap& map, MeshPart part = MeshPart::All);

#endif
