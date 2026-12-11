#include "ui_layout.h"
#include <algorithm>
#include <cmath>

namespace ui {

namespace {
// The screen tabs, at the top right of the canvas.
constexpr float TAB_W = 9.5f;
constexpr float TAB_H = 7.f;
constexpr float TAB_GAP = 1.f;
constexpr float TABS_RIGHT = 158.f;
constexpr float TABS_Y = 88.f; // centred on the title rule
} // namespace

Rect visibleArea(float canvasW, float canvasH, int resX, int resY) {
	float aspect = static_cast<float>(resX) / static_cast<float>(resY);
	if (aspect >= canvasW / canvasH) {
		float w = canvasH * aspect;
		return {(canvasW - w) / 2, 0, w, canvasH};
	}
	float h = canvasW / aspect;
	return {0, (canvasH - h) / 2, canvasW, h};
}

void toCanvas(const Rect& area, int resX, int resY, int mouseX, int mouseY, float& x, float& y) {
	x = area.x + area.w * static_cast<float>(mouseX) / static_cast<float>(resX);
	y = area.y + area.h - area.h * static_cast<float>(mouseY) / static_cast<float>(resY);
}

void toWindow(const Rect& area, int resX, int resY, float x, float y, int& mouseX, int& mouseY) {
	mouseX = static_cast<int>(std::lround((x - area.x) / area.w * static_cast<float>(resX)));
	mouseY = static_cast<int>(std::lround((area.y + area.h - y) / area.h * static_cast<float>(resY)));
}

Rect screenTabRect(int tab) {
	float x0 = TABS_RIGHT - SCREEN_TAB_COUNT * TAB_W - (SCREEN_TAB_COUNT - 1) * TAB_GAP;
	return {x0 + static_cast<float>(tab) * (TAB_W + TAB_GAP), TABS_Y, TAB_W, TAB_H};
}

int screenTabAt(float x, float y) {
	for (int tab = 0; tab < SCREEN_TAB_COUNT; tab++)
		if (screenTabRect(tab).contains(x, y))
			return tab;
	return -1;
}

Rect tooltipRect(const Rect& anchor, float w, float h, const Rect& canvas) {
	Rect r = {anchor.cx() - w / 2, anchor.y - TOOLTIP_GAP - h, w, h};
	if (r.y < canvas.y)
		r.y = anchor.y + anchor.h + TOOLTIP_GAP;
	if (r.y + r.h > canvas.y + canvas.h) { // no room under or above: beside it
		r.y = anchor.cy() - h / 2;
		r.x = anchor.x + anchor.w + TOOLTIP_GAP;
		if (r.x + r.w > canvas.x + canvas.w)
			r.x = anchor.x - TOOLTIP_GAP - w;
	}
	r.x = std::clamp(r.x, canvas.x, std::max(canvas.x, canvas.x + canvas.w - w));
	r.y = std::clamp(r.y, canvas.y, std::max(canvas.y, canvas.y + canvas.h - h));
	return r;
}

bool TooltipTimer::Want(const Rect& anchor, const std::string& text, int now) {
	if (text.empty()) {
		text_.clear();
		hidden_ = false;
		return false;
	}
	if (text != text_ || anchor != anchor_) {
		anchor_ = anchor;
		text_ = text;
		since_ = now;
		hidden_ = false;
	}
	return !hidden_ && now - since_ >= TOOLTIP_DELAY_MS;
}

int nearestRect(const std::vector<Rect>& rects, int from, int dx, int dy) {
	if (from < 0 || from >= static_cast<int>(rects.size()))
		return -1;
	const Rect& at = rects[static_cast<size_t>(from)];
	int best = -1;
	float bestScore = 0.f;
	for (int i = 0; i < static_cast<int>(rects.size()); i++) {
		const Rect& r = rects[static_cast<size_t>(i)];
		const float along = (r.cx() - at.cx()) * static_cast<float>(dx) + (r.cy() - at.cy()) * static_cast<float>(dy);
		if (i == from || along <= 0.01f)
			continue;
		// The gap between the two across the move, 0 where they overlap (a row's narrower control under a wider one).
		const float across = dx != 0 ? std::max({0.f, r.y - (at.y + at.h), at.y - (r.y + r.h)})
									 : std::max({0.f, r.x - (at.x + at.w), at.x - (r.x + r.w)});
		const float score = along + 2.f * across;
		if (best < 0 || score < bestScore) {
			best = i;
			bestScore = score;
		}
	}
	return best;
}

} // namespace ui

namespace StatusBox {
namespace {
constexpr float LINE_H = 5.f; // baseline to baseline
constexpr float PAD_X = 6.f; // text to the side frames
constexpr float GLYPH_LOW = 1.5f; // the hudBody font (4.2) draws its letters this far above the pen y...
constexpr float GLYPH_HIGH = 3.5f; // ...up to here
constexpr float PAD_Y = 2.4f; // letters to the top and bottom frames
constexpr float MIN_WIDTH = 40.f;
constexpr float FADE_IN_MS = 150.f;
constexpr float FADE_OUT_MS = 500.f;
} // namespace

std::vector<std::string> SplitLines(const std::string& message) {
	std::vector<std::string> lines;
	for (size_t start = 0; start <= message.size();) {
		size_t end = std::min(message.find('\n', start), message.size());
		lines.push_back(message.substr(start, end - start));
		start = end + 1;
	}
	while (!lines.empty() && lines.back().empty()) // "Now you are level 2\n"
		lines.pop_back();
	return lines;
}

float Alpha(int ageMs, int shownMs) { return FadeAlpha(ageMs, shownMs - ageMs); }

float FadeAlpha(int sinceMs, int leftMs) {
	return std::clamp(
		std::min(static_cast<float>(sinceMs) / FADE_IN_MS, static_cast<float>(leftMs) / FADE_OUT_MS),
		0.f,
		1.f
	);
}

ui::Rect Box(float canvasW, float textW, int lines, float top) {
	float w = std::max(MIN_WIDTH, textW + 2 * PAD_X);
	float h = 2 * PAD_Y + GLYPH_HIGH - GLYPH_LOW + LINE_H * static_cast<float>(lines - 1);
	return {(canvasW - w) / 2, top - h, w, h};
}

float LineY(int i, float top) {
	float y = top - PAD_Y - GLYPH_HIGH;
	for (int k = 0; k < i; k++)
		y -= LINE_H;
	return y;
}
} // namespace StatusBox
