#include "spellbook_page.h"
#include <algorithm>

namespace {

constexpr float TAB_W = 20.f, TAB_H = 6.f, ROW_H = 6.5f, GAP = 1.f, SET_W = 7.f;

} // namespace

SpellbookLayout spellbookLayout(int tabs, int rows) {
	using ui::Rect;
	const Rect& page = ui::SPELLBOOK_PAGE;
	SpellbookLayout l;
	l.band = {page.x + 3.f, page.y + page.h - 13.f, page.w - 6.f, 2.4f};
	l.field = {page.x + 3.f, page.y + 3.f, page.w - 6.f, l.band.y - page.y - 4.5f};
	l.title = {page.x + 20.f, l.band.y + l.band.h + 1.f, page.w - 40.f, page.y + page.h - l.band.y - l.band.h - 3.f};
	l.hint = {l.field.x + 1.f, l.field.y + 0.5f, l.field.w - 2.f, 4.f};
	const float top = l.field.y + l.field.h - GAP;
	for (int i = 0; i < tabs; i++)
		l.tabs.push_back({l.field.x + GAP, top - static_cast<float>(i + 1) * (TAB_H + GAP) + GAP, TAB_W, TAB_H});
	const float left = l.field.x + GAP + TAB_W + 2.f * GAP;
	const float right = l.field.x + l.field.w - GAP;
	for (int i = 0; i < std::min(rows, SPELLBOOK_ROWS); i++) {
		const float y = top - static_cast<float>(i + 1) * (ROW_H + GAP) + GAP;
		l.rows.push_back({left, y, right - left - SET_W - GAP, ROW_H});
		l.setTiles.push_back({right - SET_W, y + 0.5f, SET_W, ROW_H - 1.f});
	}
	return l;
}

SpellbookHit spellbookAt(const SpellbookLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.tabs.size(); i++)
		if (layout.tabs[i].contains(x, y))
			return {SpellbookHit::Kind::Tab, static_cast<int>(i)};
	for (size_t i = 0; i < layout.setTiles.size(); i++)
		if (layout.setTiles[i].contains(x, y))
			return {SpellbookHit::Kind::Set, static_cast<int>(i)};
	for (size_t i = 0; i < layout.rows.size(); i++)
		if (layout.rows[i].contains(x, y))
			return {SpellbookHit::Kind::Spell, static_cast<int>(i)};
	return {};
}
