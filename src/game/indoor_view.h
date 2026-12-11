#ifndef INDOOR_VIEW_H
#define INDOOR_VIEW_H

#include <memory>
#include <vector>
#include "../render/textures.h"
#include "../world/indoor.h"
#include "../world/tables.h"

// An indoor map's walls, floors and ceilings drawn (plan map-indoor): the mesh built at load (indoor_mesh.h), one
// vertex array per texture, each with its normal map (textures.tsv's picture and <picture>_n.png).
class IndoorView {
  public:
	IndoorView() = default;
	~IndoorView();
	IndoorView(const IndoorView&) = delete;
	IndoorView& operator=(const IndoorView&) = delete;

	// The textures and the meshes; with a GL context.
	void build(const IndoorMap& map, const Tables& tables);
	// Lit (between Lighting::begin and end), under gProj and gMv.
	void draw();

  private:
	struct Part { // one texture's triangles
		unsigned vao = 0, vertices = 0, indices = 0;
		int count = 0;
		std::unique_ptr<Texture> texture, normals;
	};
	std::vector<Part> parts;
};

#endif
