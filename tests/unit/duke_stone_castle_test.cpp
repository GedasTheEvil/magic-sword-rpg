// The duke's castle of stone and brick (plan duke-stone-castle): the tallest in the land, its ring closed.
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
#include <optional>
#include <string>
#include <vector>

namespace {
constexpr float PALISADE_HALF = 3.f; // metres: half a stretch

// Metres from the ground to the model's highest point.
float heightOf(const Tables& tables, const std::string& id) {
	const DecorRow* row = tables.decorRow(id);
	REQUIRE(row != nullptr);
	Md3Mesh mesh;
	REQUIRE(mesh.Load(Paths::find(MEDIA_DIR "models/decor", row->model + ".md3").c_str()));
	float top = 0.f;
	for (int i = 0; i < mesh.vertexCount; i++)
		top = std::max(top, mesh.Vertex(0, i)[1]);
	return top;
}
} // namespace

TEST_CASE("duke-stone-castle: the duke's keep is taller than every church, kremlin and Order tower") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	const float keep = heightOf(*tables, "duke_hall");
	for (const char* other :
		 {"wooden_church",
		  "stone_church",
		  "fort_church",
		  "kremlin_church",
		  "kremlin_tower",
		  "kremlin_gate",
		  "kremlin_terem",
		  "order_tower",
		  "order_gate",
		  "order_convent"}) {
		CAPTURE(other);
		CHECK(keep > heightOf(*tables, other) + 5.f);
	}
}

TEST_CASE("duke-stone-castle: the palisade's stretches meet each other or end inside the towers and the gate") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
	REQUIRE(tables);
	const std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	REQUIRE(kernave);
	std::vector<Obstacle> ring;
	std::vector<const PlacedDecor*> stretches;
	for (const PlacedDecor& d : kernave->text.decor) {
		if (std::hypot(d.x - 218.f, d.z - 220.f) > 18.f)
			continue;
		if (d.id == "palisade")
			stretches.push_back(&d);
		if (d.id == "palisade" || d.id == "duke_gate" || d.id == "duke_tower")
			for (const CollisionBox& box : tables->decorRow(d.id)->box.boxes)
				ring.push_back(Obstacle{box, d.x, 0.f, d.z, d.yawDeg, true, true});
	}
	REQUIRE(stretches.size() == 16);
	for (const PlacedDecor* d : stretches) {
		const Obstacle own{CollisionBox{}, d->x, 0.f, d->z, d->yawDeg, true, true};
		for (const float end : {-PALISADE_HALF, PALISADE_HALF}) {
			const PlanPoint at = own.world({end, 0.f});
			CAPTURE(at.x);
			CAPTURE(at.z);
			const auto holds = [&](const Obstacle& o) {
				const PlanPoint p = o.local(at.x, at.z); // from the box's middle
				return std::abs(p.x) < o.box.halfX + 0.3f && std::abs(p.z) < o.box.halfZ + 0.6f &&
					   (o.x != d->x || o.z != d->z);
			};
			CHECK(std::ranges::any_of(ring, holds));
		}
	}
}
