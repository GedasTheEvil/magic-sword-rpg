#include "map_screen.h"
#include "knowledge.h"

bool readsMaps(const Party& party) { return knows(party, "cartography"); }

MapScreenLayout mapScreenLayout() {
	MapScreenLayout l;
	const float top = 98.f, side = top - ui::SCREEN_BOTTOM - 3.f;
	l.map = {14.f, top - side, side, side};
	const float right = l.map.x + l.map.w + 4.f, w = 146.f - right;
	l.title = {right, top - 8.f, w, 8.f};
	l.band = {right, l.title.y - 3.4f, w, 2.4f};
	l.close = {right + 4.f, l.map.y, w - 8.f, 7.f};
	return l;
}

MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y) {
	return layout.close.contains(x, y) ? MapHit::Close : MapHit::None;
}

CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z) {
	return {r.x + area.u(x) * r.w, r.y + area.v(z) * r.h};
}
