#include "explored.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {

// A square `side` metres from (west, north), cells of at least `cell` metres, at most EXPLORED_MAX_CELLS a side.
ExploredGrid gridOver(float west, float north, float side, float cell, float sight) {
	const int cells = std::clamp(static_cast<int>(std::ceil(side / cell)), 1, EXPLORED_MAX_CELLS);
	const float metres = std::max(side, static_cast<float>(cells) * cell);
	ExploredGrid g;
	g.area = {west + metres / 2.f, north + metres / 2.f, metres, cells};
	g.seen.assign(static_cast<size_t>(cells) * static_cast<size_t>(cells), 0);
	g.sight = sight;
	return g;
}

size_t cellIndex(const MinimapArea& area, int col, int row) {
	return static_cast<size_t>(row) * static_cast<size_t>(area.cells) + static_cast<size_t>(col);
}

} // namespace

void ExploredGrid::see(float x, float z) {
	const int cells = area.cells;
	const float cell = area.metres / static_cast<float>(cells);
	const float west = area.x - area.metres / 2.f, north = area.z - area.metres / 2.f;
	const auto index = [&](float at, float from) { return static_cast<int>(std::floor((at - from) / cell)); };
	const int c0 = std::max(0, index(x - sight, west)), c1 = std::min(cells - 1, index(x + sight, west));
	const int r0 = std::max(0, index(z - sight, north)), r1 = std::min(cells - 1, index(z + sight, north));
	for (int row = r0; row <= r1; row++)
		for (int col = c0; col <= c1; col++) {
			const float dx = area.cellX(col) - x, dz = area.cellZ(row) - z;
			if (dx * dx + dz * dz <= sight * sight)
				seen[cellIndex(area, col, row)] = 1;
		}
	const int col = index(x, west), row = index(z, north);
	if (col >= 0 && row >= 0 && col < cells && row < cells)
		seen[cellIndex(area, col, row)] = 1;
}

bool ExploredGrid::seenAt(int col, int row) const {
	return col >= 0 && row >= 0 && col < area.cells && row < area.cells && seen[cellIndex(area, col, row)] != 0;
}

bool ExploredGrid::seenAt(float x, float z) const {
	const float cell = area.metres / static_cast<float>(area.cells);
	const float col = std::floor((x - (area.x - area.metres / 2.f)) / cell);
	const float row = std::floor((z - (area.z - area.metres / 2.f)) / cell);
	return seenAt(static_cast<int>(col), static_cast<int>(row));
}

int ExploredGrid::count() const { return static_cast<int>(std::ranges::count(seen, 1)); }

ExploredGrid exploredGrid(const Region& region) {
	return gridOver(0.f, 0.f, std::max(region.sizeX(), region.sizeZ()), EXPLORED_CELL_OUTDOORS, SIGHT_OUTDOORS);
}

ExploredGrid exploredGrid(const IndoorMap& map) {
	float west = std::numeric_limits<float>::max(), north = west;
	float east = std::numeric_limits<float>::lowest(), south = east;
	for (const Sector& s : map.sectors)
		for (const PlanPoint& p : s.points) {
			west = std::min(west, p.x);
			east = std::max(east, p.x);
			north = std::min(north, p.z);
			south = std::max(south, p.z);
		}
	if (west > east)
		west = east = north = south = 0.f;
	const float side = std::max(east - west, south - north) + 2.f * INDOOR_MARGIN;
	return gridOver( // centred on the sectors
		(west + east - side) / 2.f,
		(north + south - side) / 2.f,
		side,
		EXPLORED_CELL_INDOORS,
		SIGHT_INDOORS
	);
}

bool minimapShows(const MinimapArea& area, const ExploredGrid& seen, float x, float z) {
	const float near = MINIMAP_STEPS.front().metres / 2.f;
	return (std::abs(x - area.x) <= near && std::abs(z - area.z) <= near) || seen.seenAt(x, z);
}

void blankUnseen(std::vector<MapTone>& tones, const MinimapArea& area, const ExploredGrid& seen) {
	for (size_t i = 0; i < tones.size(); i++) {
		const int cell = static_cast<int>(i);
		if (!minimapShows(area, seen, area.cellX(cell % area.cells), area.cellZ(cell / area.cells)))
			tones[i] = MapTone::None;
	}
}
