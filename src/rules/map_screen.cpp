#include "map_screen.h"
#include "knowledge.h"

bool readsMaps(const Party& party) { return knows(party, "cartography"); }

void MapPages::open(bool readsMaps) {
	area = readsMaps;
	page = readsMaps ? MapPage::Area : MapPage::World;
}

void MapPages::back() { page = page == MapPage::World && area ? MapPage::Area : MapPage::Closed; }

MapScreenLayout mapScreenLayout() {
	MapScreenLayout l;
	const float top = 98.f, side = top - ui::SCREEN_BOTTOM - 3.f;
	l.map = {14.f, top - side, side, side};
	const float right = l.map.x + l.map.w + 4.f, w = 146.f - right;
	l.title = {right, top - 8.f, w, 8.f};
	l.band = {right, l.title.y - 3.4f, w, 2.4f};
	l.close = {right + 4.f, l.map.y, w - 8.f, 7.f};
	l.world = {l.close.x, l.close.y + l.close.h + 2.f, l.close.w, l.close.h};
	return l;
}

MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y) {
	return layout.world.contains(x, y) ? MapHit::World : layout.close.contains(x, y) ? MapHit::Close : MapHit::None;
}

WorldMapLayout worldMapLayout() {
	constexpr float TOP = 99.f, BOTTOM = ui::SCREEN_BOTTOM + 1.f, GAP = 2.f, MARGIN = 1.f;
	WorldMapLayout l;
	const float h = TOP - BOTTOM, w = h * WORLD_MAP_ASPECT;
	l.picture = {MARGIN, BOTTOM, w, h};
	const float x = MARGIN + w + GAP;
	l.back = {x, BOTTOM, ui::CANVAS_W - MARGIN - x, 7.f};
	return l;
}

CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z) {
	return {r.x + area.u(x) * r.w, r.y + area.v(z) * r.h};
}
