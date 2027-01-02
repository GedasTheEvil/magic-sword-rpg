#ifndef MINIMAP_H
#define MINIMAP_H

#include "indoor.h"
#include "region.h"
#include "tables_fwd.h"
#include <array>
#include <cstdint>
#include <vector>

// What the party bar's minimap shows (plan party-ui), GL-free: a square of the map around the party, north up, cut
// into cells; each cell a tone the bar colours. Outdoors the region's surface (water where the ground is under the
// water height); indoors the floor of the sector the party could stand in there, its texture's surface.

enum class MapTone : std::uint8_t { None, Grass, Dirt, Sand, Road, Rock, Lakebed, Field, Forest, Moss, Water };

// The tone of a surface kind (SurfaceKind's order, after None).
[[nodiscard]] constexpr MapTone toneOf(SurfaceKind kind) { return static_cast<MapTone>(static_cast<int>(kind) + 1); }

// A square `metres` wide centred on (x, z), `cells` a side: the tones row by row, the north row first, west to east.
// Cell (col, row) shows the point at its centre.
struct MinimapArea {
	float x = 0.f, z = 0.f;
	float metres = 48.f;
	int cells = 32;

	// The world point at the centre of cell (col, row).
	[[nodiscard]] float cellX(int col) const;
	[[nodiscard]] float cellZ(int row) const;
	// Where a world point falls in the square: 0..1 east (u) and north (v, 1 at the north edge); outside it below 0 or
	// above 1.
	[[nodiscard]] float u(float worldX) const { return (worldX - x) / metres + 0.5f; }
	[[nodiscard]] float v(float worldZ) const { return 0.5f - (worldZ - z) / metres; }
};

// The minimap's zoom (plan minimap-zoom): the closest step first, where it starts; more cells on the wider ones so the
// roads stay visible.
struct MinimapStep {
	float metres; // across
	int cells; // a side
};
inline constexpr std::array<MinimapStep, 3> MINIMAP_STEPS = {{{48.f, 32}, {96.f, 64}, {192.f, 96}}};
// The step `by` steps wider (below 0: closer), held at the ends.
[[nodiscard]] int minimapStep(int step, int by);
// The square of a step around (x, z), its centre on the cell grid so the picture does not shift between samples.
[[nodiscard]] MinimapArea minimapArea(int step, float x, float z);

// Outside the region: None.
[[nodiscard]] std::vector<MapTone> minimapTones(const Region& region, const MinimapArea& area);
// Indoors: the floor of the highest sector there whose floor is at most a storey (STOREY metres) above `feet`, so a
// gallery overhead stays hidden; None where there is none, and behind a secret door still shut (hiddenSectors).
[[nodiscard]] std::vector<MapTone>
minimapTones(const IndoorMap& map, const Tables& tables, const MinimapArea& area, float feet);

// By sector: whether it is a shut secret door or lies behind one, no other way in from the entrances (plan
// traps-secret-doors). Any other door counts as a way in. None are without a secret door.
[[nodiscard]] std::vector<bool> hiddenSectors(const IndoorMap& map);

constexpr float MINIMAP_STOREY = 2.5f;

#endif
