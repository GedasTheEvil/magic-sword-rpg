#include "dialog_layout.h"

#include <algorithm>
#include <cmath>

namespace ui {

namespace {
constexpr float MARGIN = 3.f; // the page's frame to its parts
constexpr float BAND_H = 2.4f;
constexpr float TITLE_H = 7.f;
constexpr float GAP = 2.f;
constexpr float PICTURE_ASPECT = 1.15f; // width over height
} // namespace

DialogLayout dialogLayout(bool picture, int options) {
	DialogLayout l;
	l.page = picture ? DIALOG_PAGE : QUESTION_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const Rect body = {p.x + MARGIN, p.y + MARGIN, p.w - 2 * MARGIN, l.band.y - GAP - p.y - MARGIN};
	Rect column = body;
	l.picture = {body.x, body.y, 0.f, 0.f};
	if (picture) {
		l.picture = {body.x, body.y, body.h * PICTURE_ASPECT, body.h};
		column = {l.picture.x + l.picture.w + GAP, body.y, body.w - l.picture.w - GAP, body.h};
	}
	const auto n = static_cast<float>(options);
	const float tileW = std::min(DIALOG_TILE_W, (column.w - (n - 1.f) * DIALOG_TILE_GAP) / n); // narrower to fit
	const float total = n * tileW + (n - 1.f) * DIALOG_TILE_GAP;
	float x = column.cx() - total / 2.f;
	for (int i = 0; i < options; i++) {
		l.options.push_back({x, column.y, tileW, DIALOG_TILE_H});
		x += tileW + DIALOG_TILE_GAP;
	}
	const float below = options > 0 ? DIALOG_TILE_H + GAP : 0.f;
	l.text = {column.x, column.y + below, column.w, column.h - below};
	return l;
}

RestLayout restLayout(int options) {
	RestLayout l;
	l.page = DIALOG_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const Rect body = {p.x + MARGIN, p.y + MARGIN, p.w - 2 * MARGIN, l.band.y - GAP - p.y - MARGIN};
	const auto n = static_cast<float>(std::max(options, 1));
	const float tileW = std::min(DIALOG_TILE_W, (body.w - (n - 1.f) * DIALOG_TILE_GAP) / n);
	const float total = n * tileW + (n - 1.f) * DIALOG_TILE_GAP;
	float x = body.cx() - total / 2.f;
	for (int i = 0; i < options; i++) {
		l.options.push_back({x, body.y, tileW, DIALOG_TILE_H});
		x += tileW + DIALOG_TILE_GAP;
	}
	const float top = body.y + DIALOG_TILE_H + GAP;
	const float side = body.y + body.h - top;
	l.sky = {body.x, top, side, side};
	l.text = {body.x + side + GAP, top, body.w - side - GAP, side};
	return l;
}

int dialogOptionAt(const DialogLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.options.size(); i++)
		if (layout.options[i].contains(x, y))
			return static_cast<int>(i);
	return -1;
}

namespace {

constexpr float SCREEN_MARGIN = 6.f; // the full screen's canvas edge to its parts
constexpr float CARD_FACE = 26.f; // a person's portrait, a side
constexpr float CARD_LABEL_H = 5.f;
constexpr float CARD_GAP = 2.f;
constexpr float TALK_TILE_W = 21.f;

// The tiles in rows of TALK_ROW_TILES across `area`'s width, the first row at its top, left to right.
std::vector<Rect> tileRows(const Rect& area, int options) {
	std::vector<Rect> out;
	const float w = std::min(TALK_TILE_W, (area.w - (TALK_ROW_TILES - 1) * DIALOG_TILE_GAP) / TALK_ROW_TILES);
	for (int i = 0; i < options; i++) {
		const int row = i / TALK_ROW_TILES, col = i % TALK_ROW_TILES;
		const auto r = static_cast<float>(row), c = static_cast<float>(col);
		out.push_back(
			{area.x + c * (w + DIALOG_TILE_GAP),
			 area.y + area.h - DIALOG_TILE_H - r * (DIALOG_TILE_H + DIALOG_TILE_GAP),
			 w,
			 DIALOG_TILE_H}
		);
	}
	return out;
}

int rowsOf(int options) { return (options + TALK_ROW_TILES - 1) / TALK_ROW_TILES; }

float tilesHeight(int options) {
	const auto rows = static_cast<float>(rowsOf(options));
	return rows > 0.f ? rows * DIALOG_TILE_H + (rows - 1.f) * DIALOG_TILE_GAP : 0.f;
}

} // namespace

TalkLayout buildingLayout(int people, int options) {
	TalkLayout l;
	// Above the party bar and its message line, never over them (SCREEN_BOTTOM).
	l.page = {0.f, SCREEN_BOTTOM, CANVAS_W, CANVAS_H - SCREEN_BOTTOM};
	const float m = SCREEN_MARGIN, bottom = SCREEN_BOTTOM;
	l.title = {m, CANVAS_H - m - TITLE_H, CANVAS_W - 2 * m, TITLE_H};
	l.band = {m, l.title.y - 1.f - BAND_H, CANVAS_W - 2 * m, BAND_H};
	const float top = l.band.y - GAP;
	// The cards two a row, smaller when their rows would not fit down to the bottom.
	const float rows = std::ceil(static_cast<float>(people) / 2.f);
	const float face = rows > 0.f ? std::min(CARD_FACE, (top - bottom + CARD_GAP) / rows - CARD_LABEL_H - CARD_GAP)
								  : CARD_FACE;
	const float peopleW = 2 * CARD_FACE + CARD_GAP;
	for (int i = 0; i < people; i++) {
		const int r = i / 2, c = i % 2;
		const auto row = static_cast<float>(r), col = static_cast<float>(c);
		const float x = m + col * (face + CARD_GAP);
		const float y = top - (row + 1.f) * (face + CARD_LABEL_H + CARD_GAP) + CARD_GAP;
		l.people.push_back({{x, y + CARD_LABEL_H, face, face}, {x, y, face, CARD_LABEL_H}});
	}
	const float x = m + peopleW + 2 * GAP, w = CANVAS_W - m - x;
	const float tilesH = tilesHeight(options);
	const Rect tiles = {x, bottom, w, tilesH};
	l.options = tileRows(tiles, options);
	const float textY = bottom + (tilesH > 0.f ? tilesH + GAP : 0.f);
	l.text = {x, textY, w, top - textY};
	return l;
}

TalkLayout shopLayout(int options) {
	TalkLayout l;
	l.page = {0.f, SCREEN_BOTTOM, CANVAS_W, CANVAS_H - SCREEN_BOTTOM};
	const float m = SCREEN_MARGIN, bottom = SCREEN_BOTTOM;
	l.title = {m, CANVAS_H - m - TITLE_H, CANVAS_W - 2 * m, TITLE_H};
	l.band = {m, l.title.y - 1.f - BAND_H, CANVAS_W - 2 * m, BAND_H};
	const float top = l.band.y - GAP;
	const float columnW = 2 * CARD_FACE + CARD_GAP;
	const int rows = (options + 1) / 2;
	const float tileW = (columnW - DIALOG_TILE_GAP) / 2;
	const float tilesH = rows > 0 ? static_cast<float>(rows) * (DIALOG_TILE_H + DIALOG_TILE_GAP) - DIALOG_TILE_GAP
								  : 0.f;
	const float face = std::min(CARD_FACE, top - bottom - tilesH - GAP - CARD_LABEL_H);
	const float x = m + (columnW - face) / 2;
	l.people.push_back({{x, top - face, face, face}, {x, top - face - CARD_LABEL_H, face, CARD_LABEL_H}});
	for (int i = 0; i < options; i++) {
		const int r = i / 2; // two a row
		const auto row = static_cast<float>(r), col = static_cast<float>(i % 2);
		l.options.push_back(
			{m + col * (tileW + DIALOG_TILE_GAP),
			 bottom + tilesH - DIALOG_TILE_H - row * (DIALOG_TILE_H + DIALOG_TILE_GAP),
			 tileW,
			 DIALOG_TILE_H}
		);
	}
	const float fx = m + columnW + 2 * GAP;
	l.text = {fx, bottom, CANVAS_W - m - fx, top - bottom};
	return l;
}

FieldGrid fieldGrid(const Rect& field, int cols, int rows, int widest) {
	constexpr float PAD = 1.5f, HEADING_H = 6.f;
	FieldGrid g;
	g.cols = cols;
	g.rows = rows;
	g.heading = {field.x + PAD, field.y + field.h - PAD - HEADING_H, field.w - 2 * PAD, HEADING_H};
	const float h = g.heading.y - field.y - 2 * PAD;
	g.cell = std::min((field.w - 2 * PAD) / static_cast<float>(std::max(widest, cols)), h / static_cast<float>(rows));
	const float w = g.cell * static_cast<float>(cols), gh = g.cell * static_cast<float>(rows);
	g.grid = {field.cx() - w / 2, g.heading.y - PAD - gh, w, gh};
	return g;
}

Rect fieldCells(const FieldGrid& g, int x, int y, int w, int h) {
	const auto fx = static_cast<float>(x), fy = static_cast<float>(y);
	const auto fw = static_cast<float>(w), fh = static_cast<float>(h);
	return {g.grid.x + fx * g.cell, g.grid.y + g.grid.h - (fy + fh) * g.cell, fw * g.cell, fh * g.cell};
}

std::optional<std::pair<int, int>> fieldCellAt(const FieldGrid& g, float x, float y) {
	if (!g.grid.contains(x, y))
		return std::nullopt;
	const int cx = std::min(static_cast<int>((x - g.grid.x) / g.cell), g.cols - 1);
	const int cy = std::min(static_cast<int>((g.grid.y + g.grid.h - y) / g.cell), g.rows - 1);
	return std::pair{cx, cy};
}

TalkLayout talkBoxLayout(int options) {
	TalkLayout l;
	l.page = DIALOG_PAGE;
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.band = {p.x + MARGIN, l.title.y - 1.f - BAND_H, p.w - 2 * MARGIN, BAND_H};
	const float top = l.band.y - GAP;
	const Rect face = {p.x + MARGIN, top - CARD_FACE, CARD_FACE, CARD_FACE};
	l.people.push_back({face, {face.x, face.y - CARD_LABEL_H, CARD_FACE, CARD_LABEL_H}});
	const float x = face.x + face.w + GAP, w = p.x + p.w - MARGIN - x;
	const float tilesH = tilesHeight(options);
	l.options = tileRows({x, p.y + MARGIN, w, tilesH}, options);
	const float textY = p.y + MARGIN + (tilesH > 0.f ? tilesH + GAP : 0.f);
	l.text = {x, textY, w, top - textY};
	return l;
}

MonsterInfoLayout monsterInfoLayout(int numbers, int resistances) {
	constexpr float PICTURE = 36.f, NUMBERS_W = 34.f, RESISTANCES_W = 30.f, HEALTH_H = 2.2f;
	constexpr float PAD = 1.5f; // a field's edge to its text
	MonsterInfoLayout l;
	const float w = MARGIN + PICTURE + GAP + NUMBERS_W + GAP + RESISTANCES_W + MARGIN;
	l.page = {(CANVAS_W - w) / 2, SCREEN_BOTTOM + GAP, w, CANVAS_H - SCREEN_BOTTOM - 2 * GAP};
	const Rect& p = l.page;
	l.title = {p.x + MARGIN, p.y + p.h - MARGIN - TITLE_H, p.w - 2 * MARGIN, TITLE_H};
	l.health = {p.x + MARGIN, l.title.y - 1.f - HEALTH_H, p.w - 2 * MARGIN, HEALTH_H};
	const float top = l.health.y - GAP, bottom = p.y + MARGIN;
	l.picture = {p.x + MARGIN, top - PICTURE, PICTURE, PICTURE};
	l.effects = {l.picture.x, bottom, PICTURE, l.picture.y - GAP - bottom};
	const float numbersH = static_cast<float>(numbers) * MONSTER_INFO_LINE + 2 * PAD;
	l.numbers = {l.picture.x + PICTURE + GAP, top - numbersH, NUMBERS_W, numbersH};
	const float resistancesH = static_cast<float>(resistances + 1) * MONSTER_INFO_LINE + 2 * PAD;
	l.resistances = {l.numbers.x + NUMBERS_W + GAP, top - resistancesH, RESISTANCES_W, resistancesH};
	return l;
}

int talkPersonAt(const TalkLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.people.size(); i++)
		if (layout.people[i].face.contains(x, y) || layout.people[i].label.contains(x, y))
			return static_cast<int>(i);
	return -1;
}

int talkOptionAt(const TalkLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.options.size(); i++)
		if (layout.options[i].contains(x, y))
			return static_cast<int>(i);
	return -1;
}

} // namespace ui
