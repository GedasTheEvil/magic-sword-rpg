#include "ui_layout.h"
#include "timer.h"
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

constexpr float MESSAGE_GAP = 1.5f; // the bar's top to the message line, and that to the screens

int gScale = 100; // setScale, percent

// The canvas and its margins at scale 100.
Rect fitted(float canvasW, float canvasH, int resX, int resY) {
	const float aspect = static_cast<float>(resX) / static_cast<float>(resY);
	if (aspect >= canvasW / canvasH) {
		const float w = canvasH * aspect;
		return {(canvasW - w) / 2, 0, w, canvasH};
	}
	const float h = canvasW / aspect;
	return {0, (canvasH - h) / 2, canvasW, h};
}

// `area` seen at `scale` of its size: more margin around the same centre.
Rect shrunk(const Rect& area, float scale) {
	const float w = area.w / scale, h = area.h / scale;
	return {area.cx() - w / 2, area.cy() - h / 2, w, h};
}
} // namespace

void setScale(int percent) { gScale = std::max(percent, 1); }

float hudCanvasH() { return CANVAS_H * 100.f / static_cast<float>(gScale); }

float hudCanvasW(int resX, int resY) {
	return hudCanvasH() * static_cast<float>(resX) / static_cast<float>(std::max(resY, 1));
}

Rect visibleArea(float canvasW, float canvasH, int resX, int resY) {
	const Rect whole = fitted(canvasW, canvasH, resX, resY);
	if (gScale <= 100)
		return shrunk(whole, static_cast<float>(gScale) / 100.f);
	// The window's share under the message line's top, with its gap; the screens' parts (SCREEN_BOTTOM up) go above it.
	const PartyBarLayout bar = partyBar(hudCanvasW(resX, resY));
	const float below = (bar.message.y + bar.message.h + MESSAGE_GAP) / hudCanvasH();
	const float parts = canvasH - SCREEN_BOTTOM;
	Rect area = shrunk(whole, std::min(1.f, (1.f - below) * whole.h / parts));
	area.y = std::min(area.y, SCREEN_BOTTOM - below * area.h);
	return area;
}

Rect pageArea(int resX, int resY) {
	return shrunk(fitted(CANVAS_W, CANVAS_H, resX, resY), std::min(1.f, static_cast<float>(gScale) / 100.f));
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

Rect infoRect(const Rect& anchor, float w, float h, const Rect& canvas) {
	Rect r = {anchor.cx() - w / 2, anchor.y - INFO_GAP - h, w, h};
	if (r.y < canvas.y)
		r.y = anchor.y + anchor.h + INFO_GAP;
	if (r.y + r.h > canvas.y + canvas.h) { // no room under or above: beside it
		r.y = anchor.cy() - h / 2;
		r.x = anchor.x + anchor.w + INFO_GAP;
		if (r.x + r.w > canvas.x + canvas.w)
			r.x = anchor.x - INFO_GAP - w;
	}
	r.x = std::clamp(r.x, canvas.x, std::max(canvas.x, canvas.x + canvas.w - w));
	r.y = std::clamp(r.y, canvas.y, std::max(canvas.y, canvas.y + canvas.h - h));
	return r;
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

// ---- the party bar ----

namespace {
// The parts at scale 1, x from the group's left edge, y from the bar's bottom.
constexpr float BAR_PAD = 1.5f; // the group's edges, and the gaps between its parts
constexpr float SLOT_W = 20.f;
constexpr float SLOT_H = 16.5f;
constexpr float SLOT_GAP = 1.f;
constexpr float FACE = 15.5f; // the portrait's side
constexpr float BAR_W = 1.4f; // a health or mana bar's width
constexpr float ICON = 4.f;
constexpr float BUTTON_W = 16.f;
constexpr float NOTES_W = 8.f, NOTES_GAP = 0.8f; // plan party-notes
constexpr float MAP_SIDE = 13.f;
constexpr float COMPASS_H = 3.f;
constexpr float ZOOM_W = 4.f, ZOOM_GAP = 0.6f; // the minimap's zoom column, and the gap round it and between its parts
constexpr float CLOCK_W = 14.f, DIAL_GAP = 0.5f; // the right column: the counts, the sundial
constexpr float COUNT_H = 3.4f; // a count's row (plan hud-food-gold)
constexpr float GROUP_W = BAR_PAD + PARTY_SLOTS * SLOT_W + (PARTY_SLOTS - 1) * SLOT_GAP + BAR_PAD + BUTTON_W +
						  NOTES_GAP + NOTES_W + BAR_PAD + MAP_SIDE + ZOOM_GAP + ZOOM_W + ZOOM_GAP + CLOCK_W + BAR_PAD;
constexpr float HIRED = 10.f; // a hired helper's portrait (plan hirelings)
constexpr float MESSAGE_H = 4.f;
constexpr float MESSAGE_MAX_W = 110.f;
} // namespace

PartyBarLayout partyBar(float canvasW) {
	PartyBarLayout l;
	l.scale = std::min(1.f, canvasW / GROUP_W);
	const float s = l.scale;
	// Centred; moved right where only that lets the hired help's columns stand left of it and the window has the room.
	const float side = HIRED * s, gap = BAR_PAD * s;
	const float hiredW = HIRED_COLUMNS * (side + gap);
	float x0 = (canvasW - GROUP_W * s) / 2;
	if (x0 < hiredW && canvasW - GROUP_W * s >= hiredW)
		x0 = hiredW;
	auto at = [&](float x, float y, float w, float h) { return Rect{x0 + x * s, y * s, w * s, h * s}; };
	l.bar = {0.f, 0.f, canvasW, PARTY_BAR_H * s};
	l.band = {0.f, (PARTY_BAR_H - PARTY_BAR_BAND) * s, canvasW, PARTY_BAR_BAND * s};
	float x = BAR_PAD;
	for (PortraitSlot& p : l.slots) {
		p.slot = at(x, BAR_PAD, SLOT_W, SLOT_H);
		p.face = at(x + 0.5f, BAR_PAD + 0.5f, FACE, FACE);
		p.health = at(x + 0.5f + FACE + 0.6f, BAR_PAD + 0.5f, BAR_W, FACE);
		p.mana = at(x + 0.5f + FACE + 0.6f + BAR_W + 0.3f, BAR_PAD + 0.5f, BAR_W, FACE);
		p.icon = at(x + 0.5f + FACE - ICON - 0.4f, BAR_PAD + 0.5f + FACE - ICON - 0.4f, ICON, ICON);
		x += SLOT_W + SLOT_GAP;
	}
	x += BAR_PAD - SLOT_GAP;
	l.spellbook = at(x, BAR_PAD, BUTTON_W, SLOT_H);
	x += BUTTON_W + NOTES_GAP;
	l.notes = at(x, BAR_PAD, NOTES_W, SLOT_H);
	x += NOTES_W + BAR_PAD;
	l.minimap = at(x, BAR_PAD, MAP_SIDE, MAP_SIDE);
	l.compass = at(x, BAR_PAD + SLOT_H - COMPASS_H, MAP_SIDE, COMPASS_H);
	x += MAP_SIDE + ZOOM_GAP;
	const float zoomH = (SLOT_H - ZOOM_W - 2 * ZOOM_GAP) / 2;
	l.zoomOut = at(x, BAR_PAD, ZOOM_W, zoomH);
	l.zoomIn = at(x, BAR_PAD + zoomH + ZOOM_GAP, ZOOM_W, zoomH);
	l.zoomGlass = at(x, BAR_PAD + SLOT_H - ZOOM_W, ZOOM_W, ZOOM_W);
	x += ZOOM_W + ZOOM_GAP;
	// From the bottom up (y grows up here): the sundial, the gold, the food on top.
	const float colH = SLOT_H - 2 * (COUNT_H + DIAL_GAP);
	l.dial = at(x, BAR_PAD, CLOCK_W, colH);
	l.gold = at(x, BAR_PAD + colH + DIAL_GAP, CLOCK_W, COUNT_H);
	l.food = at(x, BAR_PAD + colH + COUNT_H + 2 * DIAL_GAP, CLOCK_W, COUNT_H);
	const float messageW = std::min(MESSAGE_MAX_W, canvasW);
	l.message = {(canvasW - messageW) / 2, l.bar.h + MESSAGE_GAP, messageW, MESSAGE_H};
	// The hired help, the first nearest the party.
	const float room = x0 + gap; // left of the first portrait
	l.hiredAbove = x0 < hiredW;
	for (int i = 0; i < HIRED_SLOTS; i++) {
		const float step = static_cast<float>(i % HIRED_COLUMNS) * (side + gap);
		const int row = i / HIRED_COLUMNS + (l.hiredAbove ? 0 : -1); // -1: in the bar
		const float y = row < 0 ? gap
								: l.message.y + l.message.h + MESSAGE_GAP + static_cast<float>(row) * (side + gap);
		l.hired[i] = {l.hiredAbove ? gap + step : room - gap - side - step, y, side, side};
	}
	return l;
}

Rect screenArea(int resX, int resY) {
	const Rect area = visibleArea(CANVAS_W, CANVAS_H, resX, resY);
	const PartyBarLayout bar = partyBar(hudCanvasW(resX, resY));
	const float barTop = area.y +
						 area.h * (bar.bar.y + bar.bar.h) / hudCanvasH(); // both canvases span the window's height
	return {area.x, barTop, area.w, area.y + area.h - barTop};
}

std::string countText(int n) {
	if (n >= 1000000)
		return std::to_string(n / 1000000) + "M+";
	return std::to_string(std::max(n, 0));
}

int portraitAt(const PartyBarLayout& layout, float x, float y) {
	for (int i = 0; i < PARTY_SLOTS; i++)
		if (layout.slots[i].slot.contains(x, y))
			return i;
	return -1;
}

int hirelingAt(const PartyBarLayout& layout, float x, float y) {
	for (int i = 0; i < HIRED_SLOTS; i++)
		if (layout.hired[i].contains(x, y))
			return i;
	return -1;
}

namespace {
Toast gMessage{MESSAGE_MS, MESSAGE_FADE_MS};
} // namespace

void message(const std::string& text) { gMessage.Show(text, GameClock::now()); }

const Toast& messageLine() { return gMessage; }

// ---- the compass ----

float headingOf(float yawDeg) {
	const float h = std::fmod(-yawDeg, 360.f);
	return h < 0.f ? h + 360.f : h;
}

std::vector<CompassMark> compassMarks(float headingDeg) {
	std::vector<CompassMark> marks;
	const int first = static_cast<int>(std::ceil((headingDeg - COMPASS_HALF_SPAN_DEG) / COMPASS_TICK_DEG));
	const int last = static_cast<int>(std::floor((headingDeg + COMPASS_HALF_SPAN_DEG) / COMPASS_TICK_DEG));
	for (int k = first; k <= last; k++) {
		const int deg = k * COMPASS_TICK_DEG;
		marks.push_back({(static_cast<float>(deg) - headingDeg) / COMPASS_HALF_SPAN_DEG, ((deg % 360) + 360) % 360});
	}
	return marks;
}

std::string compassLabel(int degrees) {
	static constexpr const char* NAMES[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
	if (degrees % 45 != 0)
		return {};
	return NAMES[(degrees / 45) % 8];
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
