#include "map_screen.h"
#include "knowledge.h"
#include <algorithm>
#include <ranges>

namespace {

constexpr float WORLD_GAP = 0.06f; // between two regions' squares, of a square's side

} // namespace

bool readsMaps(const Party& party) { return knows(party, "cartography"); }

MapScreenLayout mapScreenLayout() {
	MapScreenLayout l;
	const float top = 98.f, side = top - ui::SCREEN_BOTTOM - 3.f;
	l.map = {14.f, top - side, side, side};
	const float right = l.map.x + l.map.w + 4.f, w = 146.f - right;
	l.title = {right, top - 8.f, w, 8.f};
	l.band = {right, l.title.y - 3.4f, w, 2.4f};
	l.close = {right + 4.f, l.map.y, w - 8.f, 7.f};
	l.page = {right + 4.f, l.close.y + 9.f, w - 8.f, 7.f};
	return l;
}

MapHit mapScreenAt(const MapScreenLayout& layout, float x, float y) {
	return layout.page.contains(x, y) ? MapHit::Page : layout.close.contains(x, y) ? MapHit::Close : MapHit::None;
}

CanvasPoint mapPoint(const MinimapArea& area, const ui::Rect& r, float x, float z) {
	return {r.x + area.u(x) * r.w, r.y + area.v(z) * r.h};
}

std::vector<ui::Rect> worldRects(const std::vector<WorldPlace>& places, const ui::Rect& r) {
	if (places.empty())
		return {};
	const auto [c0, c1] = std::ranges::minmax(places | std::views::transform(&WorldPlace::col));
	const auto [r0, r1] = std::ranges::minmax(places | std::views::transform(&WorldPlace::row));
	const auto cols = static_cast<float>(c1 - c0 + 1), rows = static_cast<float>(r1 - r0 + 1);
	const float step = std::min(r.w / cols, r.h / rows), side = step * (1.f - WORLD_GAP);
	const float x0 = r.cx() - step * cols / 2.f, y0 = r.cy() + step * rows / 2.f; // the top left
	std::vector<ui::Rect> out;
	for (const WorldPlace& p : places) {
		const float x = x0 + static_cast<float>(p.col - c0) * step + (step - side) / 2.f;
		const float y = y0 - static_cast<float>(p.row - r0 + 1) * step + (step - side) / 2.f;
		out.push_back({x, y, side, side});
	}
	return out;
}

std::optional<CanvasPoint> worldMark(const MapMemory& memory, const ui::Rect& r) {
	const std::vector<ui::Rect> rects = worldRects(worldPlaces(memory.regions), r);
	for (size_t i = 0; i < memory.regions.size(); i++) {
		const KnownRegion& k = memory.regions[i];
		if (k.map != memory.region || k.side <= 0.f)
			continue;
		const MinimapArea area{k.side / 2.f, k.side / 2.f, k.side, WORLD_MAP_CELLS};
		return mapPoint(area, rects[i], memory.x, memory.z);
	}
	return std::nullopt;
}
