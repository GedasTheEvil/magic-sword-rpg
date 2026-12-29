#ifndef BORDERLAND_H
#define BORDERLAND_H

#include <array>
#include <cstdint>
#include <vector>
#include "region.h"

// The borderland (plan region-borders): the land drawn past a region's edge, so that it goes on into the haze: the
// region mirrored at each edge, then a plain skirt to the far clip. Only drawn: the rules (movement, monsters, the map
// checker) never ask here, for them the region ends at its walk limit (Region::walkLimit). GL-free.

namespace Borderland {
constexpr float FINE = 64.f; // metres past the edge with the region's own cells
constexpr float WIDTH = 512.f; // ...with the mirrored ground, in cells of MID_CELL
constexpr float SKIRT = 1024.f; // ...with the skirt, past the far clip (Z_FAR) from anywhere the party walks
constexpr float MID_CELL = 8.f, SKIRT_CELL = 64.f;
// The mirrored hills sink with the distance from the edge, or a castle mound would have a twin: from HILLS_FROM on, at
// HILLS_TO only HILLS_KEPT of what stands over the edges' mean height is left. Hollows and river beds stay.
constexpr float HILLS_FROM = 40.f, HILLS_TO = 180.f, HILLS_KEPT = 0.15f;
constexpr float TREES = 100.f; // metres past the edge the mirrored trees stand
} // namespace Borderland

// A coordinate past 0 or `size` mirrored back into the region (again and again, where the region is a small one).
[[nodiscard]] float mirrored(float at, float size);
// The ground's height and surface at any point: inside the region its own; past it the mirrored ones; past WIDTH the
// height goes on as it is there, under grass. Holds the region by reference.
class BorderGround {
  public:
	explicit BorderGround(const Region& region);
	[[nodiscard]] float heightAt(float x, float z) const;
	[[nodiscard]] SurfaceKind surfaceAt(float x, float z) const;

  private:
	const Region& region;
	float rim = 0.f; // the mean height along the four edges
};

// A piece of the drawn ground, region and borderland: cells of four or more triangles round their middle, anticlockwise
// seen from above.
struct GroundPatch {
	struct Point {
		float x = 0.f, z = 0.f;
		bool middle = false; // a cell's middle: all its own surface; else a mix of those round it
	};
	std::vector<Point> points;
	std::vector<std::array<std::uint32_t, 3>> triangles;
	bool fine = false; // the region's own cells: near enough to cast shadows
};
// The whole drawn ground in patches of at most `cells` x `cells` cells. Where cells of two sizes meet, the larger one
// takes the smaller ones' points on its side: no cracks.
[[nodiscard]] std::vector<GroundPatch> groundPatches(const Region& region, int cells);

// The region's trees and bushes (decor `tree_*`, `bush_*`) mirrored, up to TREES past the edge.
[[nodiscard]] std::vector<PlacedDecor> borderTrees(const Region& region);

#endif
