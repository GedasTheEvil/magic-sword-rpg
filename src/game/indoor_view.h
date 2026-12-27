#ifndef INDOOR_VIEW_H
#define INDOOR_VIEW_H

#include <map>
#include <memory>
#include <string>
#include <vector>
#include "../render/textures.h"
#include "../world/indoor.h"
#include "../world/indoor_mesh.h"
#include "../world/tables_fwd.h"

// An indoor map's walls, floors and ceilings drawn (plan map-indoor): the mesh built at load (indoor_mesh.h), one
// vertex array per texture, each with its normal map (textures.tsv's picture and <picture>_n.png). The movers' part
// of it (plan map-movers) has arrays of its own, refilled when they move.
class IndoorView {
  public:
	IndoorView() = default;
	~IndoorView();
	IndoorView(const IndoorView&) = delete;
	IndoorView& operator=(const IndoorView&) = delete;

	// The textures and the meshes; with a GL context.
	void build(const IndoorMap& map, const Tables& tables);
	// The moving part again, the map's movers where they stand now.
	void rebuildMoving(const IndoorMap& map, const Tables& tables);
	// Lit (between Lighting::begin and end), under gProj and gMv.
	void draw();
	// The standing water (plan bog-cave), black, over the floors under it; after everything opaque.
	void drawWater();

  private:
	struct Pictures {
		std::unique_ptr<Texture> texture, normals;
	};
	struct Part { // one texture's triangles
		unsigned vao = 0, vertices = 0, indices = 0;
		int count = 0;
		const Pictures* pictures = nullptr;
		std::string texture; // its id
	};
	std::map<std::string, Pictures> pictures; // by texture id
	std::vector<Part> parts, moving;
	Texture white; // under the water's colour
	std::vector<PlanPoint> pools; // the triangles of the sectors with a floor under the water
	float waterHeight = 0.f;

	const Pictures& picturesOf(const std::string& texture, const Tables& tables);
	// The mesh into the part's arrays (made on its first fill).
	static void fill(Part& part, const SurfaceMesh& mesh, bool dynamic);
};

#endif
