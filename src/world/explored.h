#ifndef EXPLORED_H
#define EXPLORED_H

// What the party has seen of the maps (plans map-screen, cartography), GL-free: per map a grid of cells over it, a cell
// marked once the party came within sight of its centre (walls do not block it), kept for the whole game; the regions
// visited, with their picture for the world map and their neighbours; the party's last place outdoors (the world map's
// mark while it is indoors). It fills for every party: one that learns cartography later sees where it has been.
// GameState::maps holds it (a save game will too).

#include "indoor.h"
#include "minimap.h"
#include "region.h"
#include <array>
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
constexpr int WORLD_MAP_CELLS = 64; // a region's picture on the world map, cells a side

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

// A region visited: its picture (WORLD_MAP_CELLS a side over the square of its larger size from its north-west corner),
// its neighbours by Side (empty: a closed edge).
struct KnownRegion {
	std::string map;
	float side = 0.f; // metres: the picture's square
	std::vector<MapTone> tones;
	std::array<std::string, 4> edges;
};
[[nodiscard]] KnownRegion knownRegion(const std::string& map, const Region& region);

// A region's square on the world map: the first at (0, 0), a neighbour beside it by its edge (north: the row above);
// one no edge leads to from the placed ones goes right of them all, two columns apart.
struct WorldPlace {
	int col = 0, row = 0;
	[[nodiscard]] bool operator==(const WorldPlace&) const = default;
};
[[nodiscard]] std::vector<WorldPlace> worldPlaces(const std::vector<KnownRegion>& regions);

struct MapMemory {
	std::map<std::string, ExploredGrid> grids; // by map name
	std::vector<KnownRegion> regions; // the first visit's order
	// The party's last place outdoors: the world map's mark.
	std::string region;
	float x = 0.f, z = 0.f, yawDeg = 0.f;

	// The party arrives on a map: its grid made on the first visit, kept after.
	void enter(const std::string& map, const Region& region);
	void enter(const std::string& map, const IndoorMap& indoor);
	// The party on `map` at (x, z), looking yawDeg: its grid marked; on a region, its last place outdoors.
	void see(const std::string& map, float x, float z, float yawDeg);
	[[nodiscard]] const ExploredGrid* grid(const std::string& map) const;
	[[nodiscard]] const KnownRegion* known(const std::string& map) const;
};

#endif
