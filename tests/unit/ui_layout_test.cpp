// The UI layouts as data (plan scenarios-to-unit-tests technique 5): at 4:3, 16:9 and 21:9 every part fits the canvas
// without overlap, a click on a part's centre hits it, and the fades run as they should.
#include "../../external/doctest/doctest.h"
#include "../../src/core/settings_ini.h"
#include "../../src/core/timer.h"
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

// Plan right-click-info: the info box shows only while the right button is held, never on hover alone.
TEST_CASE("the info box shows while the right button is held and goes on release (plan right-click-info)") {
	ui::InfoHold hold;
	CHECK_FALSE(hold.Shows("Spellbook (C)")); // hovering: nothing
	hold.Press();
	CHECK(hold.Shows("Spellbook (C)"));
	CHECK_FALSE(hold.Shows("")); // held over nothing with info
	hold.Release();
	CHECK_FALSE(hold.Shows("Spellbook (C)"));
	CHECK_FALSE(hold.Held());
}

// Plan ui-tooltip: under the anchor, flipped above or beside it near an edge, always inside the canvas.
TEST_CASE("an info box goes under its anchor, flips near the edges and stays inside the canvas") {
	const Rect mid = {70, 50, 10, 6};
	const Rect under = ui::infoRect(mid, 20, 5);
	CHECK(under.y + under.h == doctest::Approx(mid.y - ui::INFO_GAP));
	CHECK(under.cx() == doctest::Approx(mid.cx()));
	const Rect low = {70, 2, 10, 4};
	const Rect above = ui::infoRect(low, 20, 5);
	CHECK(above.y == doctest::Approx(low.y + low.h + ui::INFO_GAP));
	const Rect tall = {150, 2, 8, 96}; // no room under or above: beside it, on the left at the right edge
	const Rect side = ui::infoRect(tall, 20, 5);
	CHECK(side.x + side.w == doctest::Approx(tall.x - ui::INFO_GAP));
	CHECK_FALSE(side.overlaps(tall));
	for (int t = 0; t < ui::SCREEN_TAB_COUNT; t++) { // the tab names, at the top right
		const Rect tab = ui::screenTabRect(t);
		const Rect r = ui::infoRect(tab, ui::infoW(24), ui::infoH(1));
		CHECK(r.within(CANVAS));
		CHECK_FALSE(r.overlaps(tab));
	}
	for (const Rect& corner : {Rect{0, 0, 4, 4}, Rect{156, 96, 4, 4}, Rect{0, 96, 4, 4}, Rect{156, 0, 4, 4}})
		CHECK(ui::infoRect(corner, 40, 12).within(CANVAS));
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

TEST_CASE("the feedback toast shows, then fades over its last fadeMs") {
	ui::Toast toast;
	CHECK(toast.Alpha(0) == 0.f);
	toast.Show("Saved to slot 2", 1000);
	CHECK(toast.Alpha(1000) == 1.f);
	CHECK(toast.Alpha(1000 + toast.ms - toast.fadeMs / 2) == doctest::Approx(0.5f));
	CHECK(toast.Alpha(1000 + toast.ms) == 0.f);
}

// Plan party-ui: the party bar at 4:3, 16:9, 21:9, a tall window and a small one.
TEST_CASE("the party bar: every part on the canvas, none over another, the portraits not stretched") {
	constexpr Window BARS[] = {{1024, 768}, {1280, 720}, {2560, 1080}, {800, 1000}, {320, 240}, {300, 600}};
	for (const Window& win : BARS) {
		CAPTURE(win.w);
		CAPTURE(win.h);
		const float canvasW = 100.f * static_cast<float>(win.w) / static_cast<float>(win.h);
		const Rect canvas = {0, 0, canvasW, 100.f};
		const ui::PartyBarLayout l = ui::partyBar(canvasW);
		CHECK(l.bar.within(canvas));
		CHECK(l.bar.w == doctest::Approx(canvasW));
		CHECK(l.band.inset(0.001f).within(l.bar)); // a hair of rounding at an odd scale
		CHECK(l.message.within(canvas));
		CHECK(l.message.y >= l.bar.y + l.bar.h);
		std::vector<Rect> parts =
			{l.spellbook, l.notes, l.compass, l.minimap, l.zoomGlass, l.zoomIn, l.zoomOut, l.food, l.gold, l.dial};
		for (const ui::PortraitSlot& p : l.slots) {
			parts.push_back(p.slot);
			CHECK(p.face.within(p.slot));
			CHECK(p.health.within(p.slot));
			CHECK(p.mana.within(p.slot));
			CHECK(p.icon.within(p.face));
			checkApart({p.face, p.health, p.mana});
			CHECK(p.face.w == doctest::Approx(p.face.h)); // square
			CHECK(p.face.w == doctest::Approx(l.slots[0].face.w));
		}
		for (const Rect& r : parts) {
			CHECK(r.within(l.bar));
			CHECK(r.y + r.h <= l.band.y);
		}
		checkApart(parts);
		CHECK(l.minimap.w == doctest::Approx(l.minimap.h));
		CHECK(l.compass.y >= l.minimap.y + l.minimap.h);
		// The sundial (plans time-of-day, calendar): right of the minimap, wider than high (the stone seen aslant).
		CHECK(l.dial.x > l.minimap.x + l.minimap.w);
		// The minimap's zoom (plan minimap-zoom): between the two, the glass on top, [-] lowest.
		CHECK(l.zoomIn.x > l.minimap.x + l.minimap.w);
		CHECK(l.zoomIn.x + l.zoomIn.w < l.dial.x);
		CHECK(l.zoomGlass.y > l.zoomIn.y);
		CHECK(l.zoomIn.y > l.zoomOut.y);
		CHECK(l.dial.h > l.dial.w * 0.5f);
		CHECK(l.dial.h < l.dial.w);
		// The counts (plan hud-food-gold): food, gold, then the sundial, in its column, inside the bar.
		CHECK(l.food.y >= l.gold.y + l.gold.h); // y grows up: the food on top
		CHECK(l.gold.y >= l.dial.y + l.dial.h);
		CHECK(l.food.x == doctest::Approx(l.dial.x));
		CHECK(l.food.w == doctest::Approx(l.dial.w));
		CHECK(l.food.within(l.bar));
		CHECK(l.gold.within(l.bar));
		CHECK(l.dial.h > 0.f);
		// The group stays together, centred, or moved right just enough for the hired help (plan
		// spellbook-button-wider): the portraits keep their size on a wide window.
		const float left = l.slots[0].slot.x - l.bar.x, right = l.bar.x + l.bar.w - (l.dial.x + l.dial.w);
		if (left != doctest::Approx(right)) {
			CHECK(left > right);
			CHECK_FALSE(l.hiredAbove);
			CHECK(l.hired[1].x == doctest::Approx(l.hired[0].w * 0.15f)); // the outer column at the bar's edge
		}
		if (win.w * 3 >= win.h * 4)
			CHECK(l.scale > 0.9f); // 4:3: the group is wider than the canvas (plans minimap-zoom, party-notes)
		for (int i = 0; i < ui::PARTY_SLOTS; i++) {
			const Rect& r = l.slots[i].slot;
			CHECK(ui::portraitAt(l, r.cx(), r.cy()) == i);
		}
		CHECK(ui::portraitAt(l, l.spellbook.cx(), l.spellbook.cy()) == -1);
		CHECK(ui::portraitAt(l, canvasW / 2, 60.f) == -1);
	}
}

// Plan full-screen-screens: a screen fills the window above the bar, its content and the message line inside it.
TEST_CASE("a screen covers the whole window above the party bar, at every aspect") {
	for (const Window& win : WINDOWS) {
		CAPTURE(win.w);
		CAPTURE(win.h);
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, win.w, win.h);
		const Rect s = ui::screenArea(win.w, win.h);
		CHECK(s.x == doctest::Approx(area.x)); // edge to edge: no 3D view left or right...
		CHECK(s.w == doctest::Approx(area.w));
		CHECK(s.y + s.h == doctest::Approx(area.y + area.h)); // ...or above
		// Its bottom is the bar's top: the window's height fraction of both canvases.
		const float canvasW = 100.f * static_cast<float>(win.w) / static_cast<float>(win.h);
		const ui::PartyBarLayout bar = ui::partyBar(canvasW);
		CHECK((s.y - area.y) / area.h == doctest::Approx((bar.bar.y + bar.bar.h) / 100.f));
		CHECK(ui::SPELLBOOK_PAGE.within(s));
		// The message line (on the bar's canvas) lies on the screen too, under the content.
		const float messageBottom = area.y + area.h * bar.message.y / 100.f;
		const float messageTop = area.y + area.h * (bar.message.y + bar.message.h) / 100.f;
		CHECK(messageBottom >= s.y);
		CHECK(messageTop <= ui::SPELLBOOK_PAGE.y);
		CHECK(messageTop <= area.y + area.h * ui::SCREEN_BOTTOM / 100.f); // the screens' parts stay above it
	}
}

// Plan ui-scale: every scale Options offers, in every window.
namespace {
struct ScaleGuard {
	ScaleGuard() = default;
	ScaleGuard(const ScaleGuard&) = delete;
	ScaleGuard& operator=(const ScaleGuard&) = delete;
	~ScaleGuard() { ui::setScale(100); }
};

template <typename F> void atEachScale(F check) {
	const ScaleGuard guard;
	for (int scale = MIN_UI_SCALE; scale <= MAX_UI_SCALE; scale += 10)
		for (const Window& win : WINDOWS) {
			CAPTURE(scale);
			CAPTURE(win.w);
			CAPTURE(win.h);
			ui::setScale(scale);
			check(scale, win);
		}
}
} // namespace

TEST_CASE("the UI scale: the party bar's parts on the canvas, larger or smaller, a click on one hits it") {
	atEachScale([](int scale, const Window& win) {
		const float canvasW = ui::hudCanvasW(win.w, win.h), canvasH = ui::hudCanvasH();
		CHECK(canvasW / canvasH == doctest::Approx(static_cast<float>(win.w) / static_cast<float>(win.h)));
		const Rect canvas = {0, 0, canvasW, canvasH};
		const ui::PartyBarLayout l = ui::partyBar(canvasW);
		CHECK(l.bar.within(canvas));
		CHECK(l.bar.w == doctest::Approx(canvasW));
		CHECK(l.message.within(canvas));
		if (win.w * 9 >= win.h * 16 &&
			scale <= 120) // wide enough for the bar: its share of the window follows the scale
			CHECK(l.bar.h / canvasH == doctest::Approx(ui::PARTY_BAR_H * static_cast<float>(scale) / 10000.f));
		for (int i = 0; i < ui::PARTY_SLOTS; i++) {
			const Rect& r = l.slots[i].slot;
			CHECK(r.within(l.bar));
			int mx = 0, my = 0;
			float x = 0.f, y = 0.f;
			ui::toWindow(canvas, win.w, win.h, r.cx(), r.cy(), mx, my);
			ui::toCanvas(canvas, win.w, win.h, mx, my, x, y);
			CHECK(ui::portraitAt(l, x, y) == i);
		}
	});
}

TEST_CASE("the UI scale: the screens' parts in the window, above the bar and its message line; a click hits them") {
	atEachScale([](int scale, const Window& win) {
		constexpr float EDGE = 0.001f; // rounding
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, win.w, win.h);
		CHECK(area.w / area.h == doctest::Approx(static_cast<float>(win.w) / static_cast<float>(win.h)));
		CHECK(area.cx() == doctest::Approx(CANVAS.cx()));
		const Rect parts = {0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM};
		CHECK(parts.inset(EDGE).within(area));
		const Rect ground = ui::screenArea(win.w, win.h);
		CHECK(parts.inset(EDGE).within(ground));
		const ui::PartyBarLayout bar = ui::partyBar(ui::hudCanvasW(win.w, win.h));
		CHECK((ground.y - area.y) / area.h == doctest::Approx(bar.bar.h / ui::hudCanvasH()));
		const float messageTop = area.y + area.h * (bar.message.y + bar.message.h) / ui::hudCanvasH();
		CHECK(messageTop < ui::SCREEN_BOTTOM);
		float x = 0.f, y = 0.f;
		click(win, ui::SPELLBOOK_PAGE.cx(), ui::SPELLBOOK_PAGE.cy(), x, y);
		CHECK(x == doctest::Approx(ui::SPELLBOOK_PAGE.cx()).epsilon(0.01));
		CHECK(y == doctest::Approx(ui::SPELLBOOK_PAGE.cy()).epsilon(0.01));
		// The pages without the bar: whole in the window, smaller with the scale, as large as it at 100 and up.
		const Rect page = ui::pageArea(win.w, win.h);
		CHECK(CANVAS.within(page));
		CHECK(page.cy() == doctest::Approx(CANVAS.cy()));
		const float wide = std::max(ui::CANVAS_W, ui::CANVAS_H * static_cast<float>(win.w) / static_cast<float>(win.h));
		CHECK(page.w == doctest::Approx(wide * 100.f / static_cast<float>(std::min(scale, 100))));
	});
}

TEST_CASE("the spellbook page: on the 160 x 100 canvas, above the party bar") {
	CHECK(ui::SPELLBOOK_PAGE.within(CANVAS));
	CHECK(ui::SPELLBOOK_PAGE.y >= ui::PARTY_BAR_H); // both canvases 100 high on a wide window; taller ones add margins
}

TEST_CASE("the compass: the heading clockwise from north, its ticks within the strip") {
	CHECK(ui::headingOf(0.f) == 0.f);
	CHECK(ui::headingOf(90.f) == 270.f); // yaw 90 looks west
	CHECK(ui::headingOf(-90.f) == 90.f);
	CHECK(ui::headingOf(720.f + 45.f) == doctest::Approx(315.f));
	const std::vector<ui::CompassMark> north = ui::compassMarks(0.f);
	REQUIRE(north.size() == 7); // -45 to 45 every 15
	CHECK(north.front().offset == doctest::Approx(-1.f));
	CHECK(north.front().degrees == 315);
	CHECK(north[3].offset == 0.f);
	CHECK(north[3].degrees == 0);
	CHECK(north.back().degrees == 45);
	const std::vector<ui::CompassMark> turned = ui::compassMarks(100.f);
	for (const ui::CompassMark& m : turned) {
		CHECK(m.offset >= -1.f);
		CHECK(m.offset <= 1.f);
	}
	CHECK(std::ranges::any_of(turned, [](const ui::CompassMark& m) { return m.degrees == 90 && m.offset < 0.f; }));
	CHECK(ui::compassLabel(0) == "N");
	CHECK(ui::compassLabel(90) == "E");
	CHECK(ui::compassLabel(225) == "SW");
	CHECK(ui::compassLabel(15).empty());
}

TEST_CASE("the message line: a new message replaces the old, it fades after MESSAGE_MS") {
	GameClock::resetVirtual(0);
	ui::message("Can't go there");
	CHECK(ui::messageLine().text == "Can't go there");
	CHECK(ui::messageLine().Alpha(GameClock::now()) == 1.f);
	GameClock::advance(1000);
	ui::message("Found: a herb");
	CHECK(ui::messageLine().text == "Found: a herb");
	GameClock::advance(ui::MESSAGE_MS - 1);
	CHECK(ui::messageLine().Alpha(GameClock::now()) > 0.f);
	CHECK(ui::messageLine().Alpha(GameClock::now()) < 0.01f);
	GameClock::advance(1);
	CHECK(ui::messageLine().Alpha(GameClock::now()) == 0.f);
}

// Plan hud-food-gold.
TEST_CASE("a count's text: the number, from a million M+") {
	CHECK(ui::countText(0) == "0");
	CHECK(ui::countText(12) == "12");
	CHECK(ui::countText(999999) == "999999");
	CHECK(ui::countText(2500000) == "2M+");
	CHECK(ui::countText(-3) == "0");
}

TEST_CASE("the hired help's portraits: in the canvas, off the bar's other parts, smaller, a click finds them") {
	atEachScale([](int /*scale*/, const Window& win) {
		const float canvasW = ui::hudCanvasW(win.w, win.h);
		const ui::PartyBarLayout l = ui::partyBar(canvasW);
		std::vector<Rect> parts = {
			l.spellbook,
			l.notes,
			l.compass,
			l.minimap,
			l.zoomGlass,
			l.zoomIn,
			l.zoomOut,
			l.food,
			l.gold,
			l.dial,
			l.message
		};
		for (const ui::PortraitSlot& p : l.slots)
			parts.push_back(p.slot);
		for (const Rect& r : l.hired)
			for (const Rect& other : parts)
				CHECK_FALSE(r.overlaps(other));
		for (int i = 0; i < ui::HIRED_SLOTS; i++) // plan fort-steward: the followers too
			for (int k = 0; k < i; k++)
				CHECK_FALSE(l.hired[i].overlaps(l.hired[k]));
		for (int i = 0; i < ui::HIRED_SLOTS; i++) {
			const Rect& r = l.hired[i];
			CHECK(r.within({0.f, 0.f, canvasW, ui::hudCanvasH()}));
			CHECK(r.h < l.slots[0].slot.h);
			CHECK(ui::hirelingAt(l, r.cx(), r.cy()) == i);
			CHECK(ui::portraitAt(l, r.cx(), r.cy()) == -1);
		}
		CHECK(ui::hirelingAt(l, l.slots[0].face.cx(), l.slots[0].face.cy()) == -1);
	});
	CHECK_FALSE(ui::partyBar(ui::hudCanvasW(1280, 720)).hiredAbove);
	CHECK(ui::partyBar(ui::hudCanvasW(1024, 768)).hiredAbove);
}

TEST_CASE("the spellbook button: twice as wide as it was (plan spellbook-button-wider)") {
	atEachScale([](int /*scale*/, const Window& win) {
		const ui::PartyBarLayout l = ui::partyBar(ui::hudCanvasW(win.w, win.h));
		CHECK(l.spellbook.w == doctest::Approx(16.f * l.scale));
		CHECK(l.spellbook.h == doctest::Approx(l.slots[0].slot.h));
	});
}
