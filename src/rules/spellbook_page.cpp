#include "spellbook_page.h"

namespace {

constexpr int COLUMNS = 3, ROWS = 4;
constexpr float BOOK_W = 116.f; // the parchment (media/textures/spells/book/book.png: 1024 x 618)
constexpr float BINDING = 6.5f, EDGE = 3.f; // the binding left, the browned edges and stacked pages
constexpr float TAB_W = 9.f, TAB_H = 8.f, GAP = 1.f;
constexpr float PICTURE = 11.f, NAME_H = 2.8f;
constexpr float BUTTON_H = 4.5f, QUICK_W = 20.f, CLOSE_W = 13.f;

} // namespace

SpellbookLayout spellbookLayout(int tabs) {
	using ui::Rect;
	const Rect& area = ui::SPELLBOOK_PAGE;
	SpellbookLayout l;
	l.page = {area.x, area.y, BOOK_W, area.h};
	const float right = l.page.x + l.page.w - EDGE;
	l.close = {right - CLOSE_W, l.page.y + EDGE + 0.5f, CLOSE_W, BUTTON_H};
	l.quick = {l.close.x - GAP - QUICK_W, l.close.y, QUICK_W, BUTTON_H};
	const Rect grid = {
		l.page.x + BINDING + 1.f,
		l.close.y + l.close.h + GAP,
		right - l.page.x - BINDING - 1.f,
		l.page.y + l.page.h - EDGE - (l.close.y + l.close.h + GAP)
	};
	const float cellW = grid.w / COLUMNS, cellH = grid.h / ROWS;
	for (int i = 0; i < SPELLBOOK_CELLS; i++) {
		const auto k = static_cast<size_t>(i);
		const int column = i % COLUMNS, row = i / COLUMNS;
		const Rect cell = {
			grid.x + static_cast<float>(column) * cellW,
			grid.y + grid.h - static_cast<float>(row + 1) * cellH,
			cellW,
			cellH
		};
		l.cells[k] = cell;
		const float top = cell.y + cell.h - 0.5f;
		if (i == 0) { // the school's framed picture, 2:1, over the cell
			const float h = cell.h - 1.f;
			l.pictures[k] = {cell.cx() - h, cell.cy() - h / 2, 2.f * h, h};
			l.names[k] = {};
		} else {
			l.pictures[k] = {cell.cx() - PICTURE / 2, top - PICTURE, PICTURE, PICTURE};
			l.names[k] = {cell.x, top - PICTURE - NAME_H, cell.w, NAME_H};
		}
	}
	const float tabTop = l.page.y + l.page.h - EDGE;
	for (int i = 0; i < tabs; i++)
		l.tabs.push_back(
			{l.page.x + l.page.w - 1.f, tabTop - static_cast<float>(i + 1) * (TAB_H + GAP) + GAP, TAB_W, TAB_H}
		);
	return l;
}

SpellbookHit spellbookAt(const SpellbookLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.tabs.size(); i++)
		if (layout.tabs[i].contains(x, y))
			return {SpellbookHit::Kind::Tab, static_cast<int>(i)};
	if (layout.quick.contains(x, y))
		return {SpellbookHit::Kind::Quick, -1};
	if (layout.close.contains(x, y))
		return {SpellbookHit::Kind::Close, -1};
	if (layout.pictures[0].contains(x, y))
		return {SpellbookHit::Kind::School, -1};
	for (int i = 1; i < SPELLBOOK_CELLS; i++) {
		const auto k = static_cast<size_t>(i);
		if (layout.pictures[k].contains(x, y) || layout.names[k].contains(x, y))
			return {SpellbookHit::Kind::Spell, i - 1};
	}
	return {};
}
