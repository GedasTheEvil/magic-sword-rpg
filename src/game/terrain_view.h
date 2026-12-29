#ifndef TERRAIN_VIEW_H
#define TERRAIN_VIEW_H

#include <array>
#include <vector>
#include "../render/textures.h"
#include "../world/borderland.h"
#include "../world/region.h"

// The ground of an outdoor region drawn (plan map-outdoor), and the borderland round it (borderland.h, plan
// region-borders): a mesh per chunk of CHUNK_CELLS x CHUNK_CELLS cells, built once at load; the chunks beside the view
// are not drawn. Each cell is four triangles round its centre (more beside smaller cells): the centre is its own
// surface, a corner the share of each surface among the cells round it, so two surfaces blend from one cell's centre to
// the next. A surface's texture (media/textures/terrain/<kind>.png) with its normal map (<kind>_n.png) covers
// TILE_METRES of ground.
//
// The blend, a pass per surface kind in SurfaceKind's order: a triangle is drawn opaque by the first kind it has, then
// each later kind over it with the vertex alpha w / (the weights of the kinds up to it); a vertex ends at each kind's
// share of it.
class TerrainView {
  public:
	static constexpr int CHUNK_CELLS = 32;
	static constexpr float TILE_METRES = 4.f; // tools/textures/terrain.py's

	TerrainView() = default;
	~TerrainView();
	TerrainView(const TerrainView&) = delete;
	TerrainView& operator=(const TerrainView&) = delete;

	// The textures and the meshes; with a GL context.
	void build(const Region& region);
	// Lit (between Lighting::begin and end), under gProj and gMv: the ground, then the water over it.
	void draw();
	void drawWater();
	// The chunks within range metres of (x, z) as the sun's shadow casters (plan realistic-shadows: between
	// ShadowMaps::beginCapture and endCapture, under gMv): the hills shade the valleys at a low sun.
	void castShadows(float x, float z, float range) const;

  private:
	struct Pass { // one surface kind in one chunk
		unsigned vao = 0, colours = 0, indices = 0;
		int opaque = 0, blended = 0; // index counts: the opaque triangles first, then the blended ones
	};
	struct Chunk {
		unsigned vertices = 0;
		std::array<Pass, SURFACE_KINDS> passes{};
		std::array<float, 3> centre{}; // its bounding sphere, world space
		float radius = 0.f;
		bool casts = true; // shadows: not the borderland's far cells
	};
	std::vector<Chunk> chunks;
	std::array<Texture, SURFACE_KINDS> textures;
	std::array<Texture, SURFACE_KINDS> normals;
	Texture white;
	bool water = false;
	float waterHeight = 0.f, sizeX = 0.f, sizeZ = 0.f;
	void buildChunk(const BorderGround& ground, const GroundPatch& patch);
};

#endif
