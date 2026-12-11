// The UI layouts as data (plan scenarios-to-unit-tests technique 5): at 4:3, 16:9 and 21:9 every part fits the canvas
// without overlap, a click on a part's centre hits it, and the fades run as they should.
#include "../../external/doctest/doctest.h"
#include "../../src/core/ui_layout.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using ui::Rect;

namespace {
struct Window {
	int w, h;
};
constexpr Window WINDOWS[] = {{1024, 768}, {1280, 720}, {2560, 1080}, {800, 1000}}; // 4:3, 16:9, 21:9, taller

constexpr Rect CANVAS = {0, 0, ui::CANVAS_W, ui::CANVAS_H};

// A click on the window pixel nearest canvas point (x, y), back on the canvas: where the screen's code finds it.
void click(const Window& win, float x, float y, float& cx, float& cy) {
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, win.w, win.h);
	int mx = 0, my = 0;
	ui::toWindow(area, win.w, win.h, x, y, mx, my);
	ui::toCanvas(area, win.w, win.h, mx, my, cx, cy);
}

// No two of them share any area.
void checkApart(const std::vector<Rect>& rects) {
	for (size_t a = 0; a < rects.size(); a++)
		for (size_t b = a + 1; b < rects.size(); b++) {
			CAPTURE(a);
			CAPTURE(b);
			CHECK_FALSE(rects[a].overlaps(rects[b]));
		}
}

} // namespace

TEST_CASE("the canvas keeps its aspect, centred, whole in every window") {
	for (const Window& win : WINDOWS) {
		CAPTURE(win.w);
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, win.w, win.h);
		CHECK(CANVAS.within(area));
		CHECK(area.w / area.h == doctest::Approx(static_cast<float>(win.w) / static_cast<float>(win.h)));
		CHECK(area.cx() == doctest::Approx(CANVAS.cx()));
		CHECK(area.cy() == doctest::Approx(CANVAS.cy()));
		float x = 0.f, y = 0.f;
		ui::toCanvas(area, win.w, win.h, 0, 0, x, y); // the window's top left
		CHECK(x == doctest::Approx(area.x));
		CHECK(y == doctest::Approx(area.y + area.h));
		ui::toCanvas(area, win.w, win.h, win.w, win.h, x, y);
		CHECK(x == doctest::Approx(area.x + area.w));
		CHECK(y == doctest::Approx(area.y));
	}
}

TEST_CASE("the screen tabs sit in the canvas, apart, and a click on one opens it") {
	std::vector<Rect> tabs;
	for (int t = 0; t < ui::SCREEN_TAB_COUNT; t++) {
		tabs.push_back(ui::screenTabRect(t));
		CHECK(tabs.back().within(CANVAS));
	}
	checkApart(tabs);
	for (const Window& win : WINDOWS)
		for (int t = 0; t < ui::SCREEN_TAB_COUNT; t++) {
			float x = 0.f, y = 0.f;
			click(win, tabs[static_cast<size_t>(t)].cx(), tabs[static_cast<size_t>(t)].cy(), x, y);
			CHECK(ui::screenTabAt(x, y) == t);
		}
	CHECK(ui::screenTabAt(1.f, 1.f) == -1);
}

// Plan ui-tooltip: under the anchor, flipped above or beside it near an edge, always inside the canvas.
TEST_CASE("a tooltip goes under its anchor, flips near the edges and stays inside the canvas") {
	const Rect mid = {70, 50, 10, 6};
	const Rect under = ui::tooltipRect(mid, 20, 5);
	CHECK(under.y + under.h == doctest::Approx(mid.y - ui::TOOLTIP_GAP));
	CHECK(under.cx() == doctest::Approx(mid.cx()));
	const Rect low = {70, 2, 10, 4};
	const Rect above = ui::tooltipRect(low, 20, 5);
	CHECK(above.y == doctest::Approx(low.y + low.h + ui::TOOLTIP_GAP));
	const Rect tall = {150, 2, 8, 96}; // no room under or above: beside it, on the left at the right edge
	const Rect side = ui::tooltipRect(tall, 20, 5);
	CHECK(side.x + side.w == doctest::Approx(tall.x - ui::TOOLTIP_GAP));
	CHECK_FALSE(side.overlaps(tall));
	for (int t = 0; t < ui::SCREEN_TAB_COUNT; t++) { // the tab names, at the top right
		const Rect tab = ui::screenTabRect(t);
		const Rect r = ui::tooltipRect(tab, ui::tooltipW(24), ui::tooltipH(1));
		CHECK(r.within(CANVAS));
		CHECK_FALSE(r.overlaps(tab));
	}
	for (const Rect& corner : {Rect{0, 0, 4, 4}, Rect{156, 96, 4, 4}, Rect{0, 96, 4, 4}, Rect{156, 0, 4, 4}})
		CHECK(ui::tooltipRect(corner, 40, 12).within(CANVAS));
}

// Plan armor-split: the stats card's guard cells, under the grid's rule, and their text.

TEST_CASE("the status box fades in, holds and fades out, centred under the top, one line per line") {
	CHECK(StatusBox::Alpha(0, 3000) == 0.f);
	CHECK(StatusBox::Alpha(75, 3000) == doctest::Approx(0.5f));
	CHECK(StatusBox::Alpha(150, 3000) == 1.f);
	CHECK(StatusBox::Alpha(1500, 3000) == 1.f);
	CHECK(StatusBox::Alpha(2750, 3000) == doctest::Approx(0.5f));
	CHECK(StatusBox::Alpha(3000, 3000) == 0.f);
	CHECK(StatusBox::Alpha(4000, 3000) == 0.f);

	CHECK(StatusBox::SplitLines("Now you are level 2\n") == std::vector<std::string>{"Now you are level 2"});
	CHECK(StatusBox::SplitLines("a\nb").size() == 2);
	CHECK(StatusBox::SplitLines("").empty());

	for (const Window& win : WINDOWS) {
		const float canvasW = StatusBox::CANVAS_H * static_cast<float>(win.w) / static_cast<float>(win.h);
		const Rect canvas = {0, 0, canvasW, StatusBox::CANVAS_H};
		const Rect one = StatusBox::Box(canvasW, 30.f, 1);
		const Rect three = StatusBox::Box(canvasW, 30.f, 3);
		CHECK(one.within(canvas));
		CHECK(three.within(canvas));
		CHECK(one.cx() == doctest::Approx(canvasW / 2));
		CHECK(one.y + one.h == doctest::Approx(three.y + three.h)); // grows down from the top
		CHECK(three.h > one.h);
		for (int i = 0; i < 3; i++) { // every line's pen inside the box
			CHECK(StatusBox::LineY(i) > three.y);
			CHECK(StatusBox::LineY(i) < three.y + three.h);
		}
		CHECK(StatusBox::Box(canvasW, 1.f, 1).w == doctest::Approx(StatusBox::Box(canvasW, 2.f, 1).w)); // its least
	}
}

TEST_CASE("the health bar's lost part holds after a hit, then drains; a heal jumps past it") {
	PlayerHud::DamageTrail trail;
	CHECK(trail.update(1.f, 0) == 1.f);
	CHECK(trail.update(0.6f, 100) == 1.f); // the hit
	CHECK(trail.update(0.6f, 100 + PlayerHud::TRAIL_HOLD_MS) == 1.f);
	const float draining = trail.update(0.6f, 200 + PlayerHud::TRAIL_HOLD_MS);
	CHECK(draining < 1.f);
	CHECK(draining > 0.6f);
	CHECK(trail.update(0.6f, 5000) == 0.6f); // drained to the health
	CHECK(trail.update(0.9f, 5016) == doctest::Approx(0.9f));
}

TEST_CASE("the feedback toast shows, then fades over its last FADE_MS") {
	ui::Toast toast;
	CHECK(toast.Alpha(0) == 0.f);
	toast.Show("Saved to slot 2", 1000);
	CHECK(toast.Alpha(1000) == 1.f);
	CHECK(toast.Alpha(1000 + ui::Toast::MS - ui::Toast::FADE_MS / 2) == doctest::Approx(0.5f));
	CHECK(toast.Alpha(1000 + ui::Toast::MS) == 0.f);
}
