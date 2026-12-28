#include "decor_obstacles.h"
#include "../core/paths.h"
#include "../model/md3_mesh.h"
#include <map>
#include <optional>
#include <string>

std::vector<Obstacle> decorObstacles(const DecorRow& row, float x, float y, float z, float yawDeg) {
	std::vector<Obstacle> out;
	if (!row.box.solid)
		return out;
	for (const CollisionBox& box : row.box.boxes)
		out.push_back(Obstacle{box, x, y, z, yawDeg, true, true});
	if (!row.box.boxes.empty())
		return out;
	static std::map<std::string, std::optional<CollisionBox>> models;
	auto [it, added] = models.try_emplace(row.model);
	if (added) {
		Md3Mesh mesh;
		if (mesh.Load(Paths::find(MEDIA_DIR "models/decor", row.model + ".md3").c_str())) {
			const XZBox foot = mesh.Footprint(0);
			it->second = boxOfExtents(foot.minX, foot.maxX, foot.minZ, foot.maxZ, mesh.YRange(0).second, 1.f);
		}
	}
	if (it->second)
		out.push_back(Obstacle{*it->second, x, y, z, yawDeg, true, true});
	return out;
}
