// The gates of the shipped regions stand in the ground (plan gate-tower-gaps): no sky under a tower whose outer
// corner stands over lower ground than the gate's middle.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/model/md3_mesh.h"
#include "../../src/world/collision.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace {
constexpr float CORNER_REACH = 0.6f; // metres round a box's corner: the tower's own logs or stones there

// How low the model reaches near (x, z), metres over its origin.
float lowestNear(const Md3Mesh& mesh, PlanPoint at) {
	float low = std::numeric_limits<float>::max();
	for (int i = 0; i < mesh.vertexCount; i++) {
		const auto [x, y, z] = mesh.Vertex(0, i);
		if (std::hypot(x - at.x, z - at.z) < CORNER_REACH)
			low = std::min(low, y);
	}
	return low;
}

// A tower or a pier, not a gate leaf or a thing to step onto.
bool isTower(const CollisionBox& box) { return box.height > 1.f && box.halfX > 0.5f && box.halfZ > 0.5f; }
} // namespace

TEST_CASE("gate-tower-gaps: every gate's towers reach the ground at each of their corners") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	for (const char* gate : {"palisade_gate", "castle_gate", "duke_gate", "kremlin_gate", "order_gate"}) {
		CAPTURE(gate);
		const DecorRow* row = tables->decorRow(gate);
		REQUIRE(row != nullptr);
		Md3Mesh mesh;
		REQUIRE(mesh.Load(Paths::find(MEDIA_DIR "models/decor", row->model + ".md3").c_str()));
		int placed = 0;
		for (const std::string name : {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk"}) {
			CAPTURE(name);
			const std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), *tables, errors);
			REQUIRE(region);
			for (const PlacedDecor& d : region->text.decor) {
				if (d.id != gate)
					continue;
				placed++;
				CAPTURE(d.x);
				CAPTURE(d.z);
				const float base = region->heightAt(d.x, d.z);
				for (const CollisionBox& box : row->box.boxes) {
					if (!isTower(box))
						continue;
					const Obstacle tower{box, d.x, base, d.z, d.yawDeg, true, true};
					for (const float sx : {-1.f, 1.f})
						for (const float sz : {-1.f, 1.f}) {
							const PlanPoint corner{sx * box.halfX, sz * box.halfZ};
							const PlanPoint there = tower.world(corner);
							const float low = lowestNear(mesh, {box.offX + corner.x, box.offZ + corner.z});
							CAPTURE(corner.x);
							CAPTURE(corner.z);
							CHECK(base + low <= region->heightAt(there.x, there.z));
						}
				}
			}
		}
		CHECK(placed > 0);
	}
}
