#include "dialog_layout.h"

#include <algorithm>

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

int dialogOptionAt(const DialogLayout& layout, float x, float y) {
	for (size_t i = 0; i < layout.options.size(); i++)
		if (layout.options[i].contains(x, y))
			return static_cast<int>(i);
	return -1;
}

} // namespace ui
