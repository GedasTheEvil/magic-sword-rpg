#ifndef EXPLORED_H
#define EXPLORED_H

// What the party has seen of the maps (plans map-screen, cartography), GL-free: per map a grid of cells over it, a cell
// marked once the party came within sight of its centre (walls do not block it), kept for the whole game. It fills for
// every party: one that learns cartography later sees where it has been.
// GameState::maps holds it (a save game will too).

#include "indoor.h"
#include "minimap.h"
#include "region.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

constexpr float EXPLORED_CELL_OUTDOORS = 4.f; // metres a cell: a 512 m region 128 cells a side
constexpr float EXPLORED_CELL_INDOORS = 1.f;
constexpr int EXPLORED_MAX_CELLS = 256; // a larger map takes larger cells
constexpr float SIGHT_OUTDOORS = 30.f; // metres round the party it sees
constexpr float SIGHT_INDOORS = 6.f;
constexpr float INDOOR_MARGIN = 2.f; // round an indoor map's sectors

// The cells of one map: a square over it (MinimapArea's: north row first, west to east), what is seen of it.
struct ExploredGrid {
	MinimapArea area;
	std::vector<std::uint8_t> seen; // 1 seen, row by row
	float sight = SIGHT_OUTDOORS;

	// The party at (x, z): every cell whose centre is within sight, and the one it stands in.
	void see(float x, float z);
	[[nodiscard]] bool seenAt(int col, int row) const;
	// The cell a world point falls in; false outside the grid.
	[[nodiscard]] bool seenAt(float x, float z) const;
	[[nodiscard]] int count() const;
};

// Nothing seen yet: a region's grid from its north-west corner, an indoor map's centred on its sectors.
[[nodiscard]] ExploredGrid exploredGrid(const Region& region);
[[nodiscard]] ExploredGrid exploredGrid(const IndoorMap& map);

struct MapMemory {
	std::map<std::string, ExploredGrid> grids; // by map name

	// The party arrives on a map: its grid made on the first visit, kept after.
	void enter(const std::string& map, const Region& region);
	void enter(const std::string& map, const IndoorMap& indoor);
	// The party on `map` at (x, z): its grid marked.
	void see(const std::string& map, float x, float z);
	[[nodiscard]] const ExploredGrid* grid(const std::string& map) const;
};

#endif
