#ifndef MAP_SCREEN_H
#define MAP_SCREEN_H

// The map screen (plans map-screen, cartography), GL-free: M opens it for a party that can read maps (a conscious
// member knows cartography), else the message line refuses. A full screen on the 160 x 100 canvas: the map's square
// left (the map the party is on, only its seen cells: src/world/explored.h), the map's name and Close right. No world
// map yet (the user, 2026-12-18: a later plan, not limited to one area). Drawn by src/game/map_view.*;
// tests/unit/map_screen_test.cpp.

#include "character.h"
#include "../core/ui_layout.h"
#include "../world/explored.h"
#include <cstdint>

inline constexpr const char* MAP_REFUSAL = "No one can read a map";
// Whether the party may open the map screen: a conscious member knows cartography.
[[nodiscard]] bool readsMaps(const Party& party);

struct MapScreenLayout {
	ui::Rect map; // a square: the map's picture
	ui::Rect title, band; // the map's name on a label, the band under it
	ui::Rect close; // the button
};
[[nodiscard]] MapScreenLayout mapScreenLayout();

enum class MapHit : std::uint8_t { None, Close };
[[nodiscard]] MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y);

// A point on the 160 x 100 canvas.
struct CanvasPoint {
	float x = 0.f, y = 0.f;
};
// The canvas point of world point (x, z) on `area` drawn over `r` (north up).
[[nodiscard]] CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z);

#endif
