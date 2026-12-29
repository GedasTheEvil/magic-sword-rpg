// The land past a region's edge (plan region-borders): the mirror, the drawn ground without cracks, the mirrored
// trees; the walk limit, the closed edges' words, a body from an older save.
#include "../../external/doctest/doctest.h"
#include "../../src/world/borderland.h"
#include "../../src/world/explored.h"
#include "../../src/world/links.h"
#include "../../src/world/movement.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace {

// 48 x 32 cells (96 x 64 m) with a different height at every sample, a road along the west edge.
Region roughRegion() {
	Region r;
	r.width = 48;
	r.depth = 32;
	for (int j = 0; j < r.depth; j++)
		for (int i = 0; i < r.width; i++) {
			r.heights.push_back(static_cast<float>((i * 7 + j * 13) % 10));
			r.surfaces.push_back(i == 0 ? SurfaceKind::Road : SurfaceKind::Forest);
		}
	return r;
}

} // namespace

TEST_CASE("region-borders: past an edge the region is mirrored, without a step at an edge or a corner") {
	const Region r = roughRegion();
	const BorderGround land(r);
	const float sx = r.sizeX(), sz = r.sizeZ();
	CHECK(mirrored(-3.f, 10.f) == doctest::Approx(3.f));
	CHECK(mirrored(12.f, 10.f) == doctest::Approx(8.f));
	CHECK(mirrored(-13.f, 10.f) == doctest::Approx(7.f)); // mirrored twice
	CHECK(mirrored(4.f, 10.f) == doctest::Approx(4.f));
	for (float along = 0.f; along <= sz; along += 3.f) {
		CHECK(land.heightAt(-5.f, along) == doctest::Approx(r.heightAt(5.f, along)));
		CHECK(land.heightAt(sx + 5.f, along) == doctest::Approx(r.heightAt(sx - 5.f, along)));
		CHECK(std::abs(land.heightAt(-0.01f, along) - land.heightAt(0.01f, along)) < 0.1f);
		CHECK(std::abs(land.heightAt(sx - 0.01f, along) - land.heightAt(sx + 0.01f, along)) < 0.1f);
	}
	CHECK(land.heightAt(-5.f, -7.f) == doctest::Approx(r.heightAt(5.f, 7.f)));
	CHECK(land.heightAt(sx + 5.f, sz + 7.f) == doctest::Approx(r.heightAt(sx - 5.f, sz - 7.f)));
	CHECK(land.surfaceAt(-1.f, 9.f) == SurfaceKind::Road); // cell -1 is cell 0's
	CHECK(land.surfaceAt(-3.f, 9.f) == SurfaceKind::Forest);
	CHECK(r.heightAt(-5.f, 9.f) == doctest::Approx(r.heightAt(0.f, 9.f))); // the rules' ground is still clamped

	// The skirt: the height goes on, under grass.
	CHECK(land.heightAt(-900.f, 9.f) == doctest::Approx(land.heightAt(-Borderland::WIDTH, 9.f)));
	CHECK(land.surfaceAt(-900.f, 9.f) == SurfaceKind::Grass);
}

TEST_CASE("region-borders: a hill near an edge has no twin past it, a river bed runs on") {
	Region r;
	r.width = r.depth = 256;
	r.heights.assign(256 * 256, 2.f);
	r.surfaces.assign(256 * 256, SurfaceKind::Grass);
	r.heights[100 * 256 + 100] = 42.f; // a peak 200 m from the west and north edges
	r.heights[100 * 256 + 120] = -3.f;
	const BorderGround land(r);
	CHECK(land.heightAt(200.f, 200.f) == doctest::Approx(42.f)); // the region's own stays
	CHECK(land.heightAt(-200.f, 200.f) == doctest::Approx(2.f + 40.f * Borderland::HILLS_KEPT));
	CHECK(land.heightAt(-240.f, 200.f) == doctest::Approx(-3.f));
}

TEST_CASE("region-borders: the drawn ground covers everything out to the skirt's end, without a crack") {
	const Region r = roughRegion();
	using At = std::pair<float, float>;
	std::map<std::pair<At, At>, int> sides;
	double area = 0.;
	for (const GroundPatch& patch : groundPatches(r, 32))
		for (const auto& t : patch.triangles) {
			std::array<At, 3> p;
			for (size_t k = 0; k < 3; k++)
				p[k] = {patch.points[t[k]].x, patch.points[t[k]].z};
			const double twice = static_cast<double>(p[1].first - p[0].first) *
									 static_cast<double>(p[2].second - p[0].second) -
								 static_cast<double>(p[2].first - p[0].first) *
									 static_cast<double>(p[1].second - p[0].second);
			REQUIRE(twice < 0.); // anticlockwise from above (z runs south)
			area -= twice / 2.;
			for (size_t k = 0; k < 3; k++)
				sides[std::minmax(p[k], p[(k + 1) % 3])]++;
		}
	const float w = r.sizeX() + 2.f * Borderland::SKIRT, d = r.sizeZ() + 2.f * Borderland::SKIRT;
	CHECK(area == doctest::Approx(static_cast<double>(w) * static_cast<double>(d)));
	int open = 0;
	for (const auto& [side, count] : sides) {
		const auto& [a, b] = side;
		const auto rim = [](float p, float q, float size) {
			return p == q && (p == -Borderland::SKIRT || p == size + Borderland::SKIRT);
		};
		const bool outer = rim(a.first, b.first, r.sizeX()) || rim(a.second, b.second, r.sizeZ());
		open += count == (outer ? 1 : 2) ? 0 : 1; // each side is shared by two triangles, the rim's has one
	}
	CHECK(open == 0);
}

TEST_CASE("region-borders: trees and bushes are mirrored near the edges, nothing else is") {
	Region r;
	r.width = r.depth = 256;
	r.text.decor = {
		{.id = "tree_oak", .x = 10.f, .z = 200.f, .yawDeg = 30.f},
		{.id = "bush_hazel", .x = 500.f, .z = 505.f},
		{.id = "tree_oak", .x = 250.f, .z = 250.f}, // too far from every edge
		{.id = "house_log", .x = 10.f, .z = 220.f},
	};
	const std::vector<PlacedDecor> trees = borderTrees(r);
	REQUIRE(trees.size() == 4); // the oak's one, the bush's two and its corner's
	CHECK(trees[0].x == doctest::Approx(-10.f));
	CHECK(trees[0].z == doctest::Approx(200.f));
	CHECK(trees[0].yawDeg == doctest::Approx(-30.f));
	CHECK(std::ranges::any_of(trees, [](const PlacedDecor& t) {
		return t.id == "bush_hazel" && t.x == doctest::Approx(524.f) && t.z == doctest::Approx(519.f);
	}));
}

TEST_CASE("region-borders: the party and the monsters keep inside the walk limit, the outer strip is still explored") {
	const Region r = [] {
		Region flat;
		flat.width = flat.depth = 64;
		flat.heights.assign(64 * 64, 1.f);
		flat.surfaces.assign(64 * 64, SurfaceKind::Grass);
		return flat;
	}();
	const OutdoorGround ground(r);
	constexpr float NEAREST = WALK_INSET + BodyTuning::RADIUS;
	CHECK(ground.footing(NEAREST, 60.f, 1.f, BodyTuning::STEP));
	CHECK(!ground.footing(NEAREST - 0.1f, 60.f, 1.f, BodyTuning::STEP));
	CHECK(!ground.footing(60.f, 128.f - NEAREST + 0.1f, 1.f, BodyTuning::STEP));
	float x = 1.f, z = 127.f;
	ground.pushOut(x, z, 1.f, 0.f);
	CHECK(x == doctest::Approx(NEAREST));
	CHECK(z == doctest::Approx(128.f - NEAREST));

	ExploredGrid grid = exploredGrid(r);
	grid.see(NEAREST, 60.f);
	CHECK(grid.seenAt(1.f, 60.f)); // the map page names an exit once a cell at the very edge is seen
}

TEST_CASE("region-borders: a closed edge is met once per approach") {
	Region r = roughRegion();
	r.text.edges[static_cast<size_t>(Side::East)].region = "right";
	EdgeWatch watch;
	CHECK(watch.update(r, WALK_INSET + 0.3f, 30.f) == EdgeMet{Side::West, false});
	CHECK(!watch.update(r, WALK_INSET + 0.3f, 31.f));
	CHECK(!watch.update(r, WALK_INSET + 3.5f, 31.f));
	CHECK(watch.update(r, WALK_INSET + 0.3f, 31.f) == EdgeMet{Side::West, false});
	const float east = r.sizeX() - WALK_INSET;
	CHECK(watch.update(r, east - 0.3f, 30.f) == EdgeMet{Side::East, true});
	CHECK(!watch.update(r, east - 1.f, WALK_INSET + 0.3f)); // the corner's closed edge...
	CHECK(!watch.update(r, east - 0.3f, WALK_INSET + 0.3f)); // ...does not make the open one ask again
}

TEST_CASE("region-borders: an older save's party past the walk limit is moved in, too far from it to be asked") {
	Region r = roughRegion();
	std::ranges::fill(r.heights, 2.f);
	r.text.edges[static_cast<size_t>(Side::West)].region = "left";
	const OutdoorGround ground(r);
	Body body;
	body.x = 0.4f;
	body.z = 30.f;
	const std::optional<Body> in = broughtInside(ground, r, body);
	REQUIRE(in);
	CHECK(in->x == doctest::Approx(WALK_INSET + Links::EDGE_INSET));
	CHECK(in->z == doctest::Approx(30.f));
	CHECK(in->feet == doctest::Approx(2.f));
	EdgeWatch watch;
	CHECK(!watch.update(r, in->x, in->z));
	CHECK(!broughtInside(ground, r, *in));
}
