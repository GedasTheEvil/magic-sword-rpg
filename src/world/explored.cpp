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

KnownRegion knownRegion(const std::string& map, const Region& region) {
	KnownRegion k;
	k.map = map;
	k.side = std::max(region.sizeX(), region.sizeZ());
	k.tones = minimapTones(region, MinimapArea{k.side / 2.f, k.side / 2.f, k.side, WORLD_MAP_CELLS});
	for (size_t i = 0; i < k.edges.size(); i++)
		k.edges[i] = region.text.edges[i].region;
	return k;
}

std::vector<WorldPlace> worldPlaces(const std::vector<KnownRegion>& regions) {
	std::vector<WorldPlace> places(regions.size());
	std::vector<bool> placed(regions.size(), false);
	const auto indexOf = [&](const std::string& map) {
		const auto it = std::ranges::find(regions, map, &KnownRegion::map);
		return it == regions.end() ? -1 : static_cast<int>(it - regions.begin());
	};
	constexpr std::array<WorldPlace, 4> STEP = {{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}}; // by Side
	int right = -2; // the rightmost column placed
	for (size_t first = 0; first < regions.size(); first++) {
		if (placed[first])
			continue;
		places[first] = {right + 2, 0};
		placed[first] = true;
		std::vector<size_t> queue{first};
		for (size_t q = 0; q < queue.size(); q++) {
			const size_t at = queue[q];
			right = std::max(right, places[at].col);
			for (size_t side = 0; side < STEP.size(); side++) {
				const int next = indexOf(regions[at].edges[side]);
				if (next < 0 || placed[static_cast<size_t>(next)])
					continue;
				places[static_cast<size_t>(next)] = {places[at].col + STEP[side].col, places[at].row + STEP[side].row};
				placed[static_cast<size_t>(next)] = true;
				queue.push_back(static_cast<size_t>(next));
			}
		}
	}
	return places;
}

void MapMemory::enter(const std::string& map, const Region& r) {
	grids.try_emplace(map, exploredGrid(r));
	if (known(map) == nullptr)
		regions.push_back(knownRegion(map, r));
}

void MapMemory::enter(const std::string& map, const IndoorMap& indoor) { grids.try_emplace(map, exploredGrid(indoor)); }

void MapMemory::see(const std::string& map, float atX, float atZ, float yaw) {
	if (const auto it = grids.find(map); it != grids.end())
		it->second.see(atX, atZ);
	if (known(map) != nullptr) {
		region = map;
		x = atX;
		z = atZ;
		yawDeg = yaw;
	}
}

const ExploredGrid* MapMemory::grid(const std::string& map) const {
	const auto it = grids.find(map);
	return it == grids.end() ? nullptr : &it->second;
}

const KnownRegion* MapMemory::known(const std::string& map) const {
	const auto it = std::ranges::find(regions, map, &KnownRegion::map);
	return it == regions.end() ? nullptr : &*it;
}
