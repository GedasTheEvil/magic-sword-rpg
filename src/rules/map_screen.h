#ifndef MAP_SCREEN_H
#define MAP_SCREEN_H

// The map screen (plans map-screen, cartography, world-map), GL-free, its two pages on the 160 x 100 canvas. The area:
// the map's square left (the map the party is on, only its seen cells: src/world/explored.h), the map's name, World map
// and Close right; only for a party that can read maps (a conscious member knows cartography). The world: one fixed
// picture of the whole world, the same for every party, nothing on it to click; M opens it at once for a party without
// a map reader. Drawn by src/game/map_view.*; tests/unit/map_screen_test.cpp.

#include "character.h"
#include "../core/ui_layout.h"
#include "../world/explored.h"
#include <cstdint>

// Whether the party may see the area's page: a conscious member knows cartography.
[[nodiscard]] bool readsMaps(const Party& party);

enum class MapPage : std::uint8_t { Closed, Area, World };

// The page shown and where back leads.
struct MapPages {
	MapPage page = MapPage::Closed;
	bool area = false; // the party reads maps: the world's page goes back to the area's

	void open(bool readsMaps);
	void showWorld() { page = MapPage::World; }
	// Escape, Close, Back: from the world to the area for a map reader, else closed.
	void back();
	void close() { page = MapPage::Closed; }
};

struct MapScreenLayout {
	ui::Rect map; // a square: the map's picture
	ui::Rect title, band; // the map's name on a label, the band under it
	ui::Rect world, close; // the buttons
};
[[nodiscard]] MapScreenLayout mapScreenLayout();

enum class MapHit : std::uint8_t { None, World, Close };
[[nodiscard]] MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y);

inline constexpr float WORLD_MAP_ASPECT = 2.f; // media/textures/ui/world_map.png, width by height
struct WorldMapLayout {
	ui::Rect picture;
	ui::Rect back; // right of it: Back or Close
};
[[nodiscard]] WorldMapLayout worldMapLayout();

// A point on the 160 x 100 canvas.
struct CanvasPoint {
	float x = 0.f, y = 0.f;
};
// The canvas point of world point (x, z) on `area` drawn over `r` (north up).
[[nodiscard]] CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z);

#endif
