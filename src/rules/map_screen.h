#ifndef MAP_SCREEN_H
#define MAP_SCREEN_H

// The map screen (plans map-screen, cartography; MM's: the local map first, the world map a button away), GL-free: M
// opens it for a party that can read maps (a conscious member knows cartography), else the message line refuses. A
// full screen on the 160 x 100 canvas: the map's square left, the map's name, the page button (World map / Area map)
// and Close right. The area page: the map the party is on, only its seen cells (src/world/explored.h); the world page:
// the regions visited, placed by their edges, the party's mark. Drawn by src/game/map_view.*;
// tests/unit/map_screen_test.cpp.

#include "character.h"
#include "../core/ui_layout.h"
#include "../world/explored.h"
#include <cstdint>
#include <optional>
#include <vector>

inline constexpr const char* MAP_REFUSAL = "No one can read a map";
// Whether the party may open the map screen: a conscious member knows cartography.
[[nodiscard]] bool readsMaps(const Party& party);

enum class MapPage : std::uint8_t { Area, World };

struct MapScreenLayout {
	ui::Rect map; // a square: the map's picture
	ui::Rect title, band; // the map's name on a label, the band under it
	ui::Rect page, close; // the buttons
};
[[nodiscard]] MapScreenLayout mapScreenLayout();

enum class MapHit : std::uint8_t { None, Page, Close };
[[nodiscard]] MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y);

// A point on the 160 x 100 canvas.
struct CanvasPoint {
	float x = 0.f, y = 0.f;
};
// The canvas point of world point (x, z) on `area` drawn over `r` (north up).
[[nodiscard]] CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z);

// The world page: each region's square inside `r`, by its place (worldPlaces), the grid centred, a gap between them.
[[nodiscard]] std::vector<ui::Rect> worldRects(const std::vector<WorldPlace>& places, const ui::Rect& r);
// The party's mark on the world page: its last place outdoors in its region's square; none before a region.
[[nodiscard]] std::optional<CanvasPoint> worldMark(const MapMemory& memory, const ui::Rect& r);

#endif
