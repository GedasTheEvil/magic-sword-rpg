#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

// Where the UI parts go and how they fade, without GL (plan scenarios-to-unit-tests technique 5): the canvas, its rects
// and the window-to-canvas mapping, the screen tabs and the status box. The drawing
// is ui_draw.h and the screens'; the unit tests check the layouts at any window size (tests/unit/ui_layout_test.cpp).

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace ui {

// The menu, inventory and riddle screens lay out on this canvas (y up); the draft map uses its height.
constexpr float CANVAS_W = 160.f;
constexpr float CANVAS_H = 100.f;

struct Rect {
	float x, y, w, h;
	[[nodiscard]] bool contains(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
	[[nodiscard]] float cx() const { return x + w / 2; }
	[[nodiscard]] float cy() const { return y + h / 2; }
	[[nodiscard]] Rect inset(float d) const { return {x + d, y + d, w - 2 * d, h - 2 * d}; }
	// Inside `outer`, edges included.
	[[nodiscard]] bool within(const Rect& outer) const {
		return x >= outer.x && y >= outer.y && x + w <= outer.x + outer.w && y + h <= outer.y + outer.h;
	}
	// Share some area (touching edges do not).
	[[nodiscard]] bool overlaps(const Rect& o) const {
		return x < o.x + o.w && o.x < x + w && y < o.y + o.h && o.y < y + h;
	}
	[[nodiscard]] bool operator==(const Rect&) const = default;
};

// A line of text shown for `ms`, fading out over the last `fadeMs`: the feedback line under a screen ("Saved to slot
// 2"), the party bar's message line (MESSAGE_LINE).
struct Toast {
	int ms = 2200;
	int fadeMs = 600;
	std::string text;
	int startMs = 0;
	void Show(const std::string& line, int now) {
		text = line;
		startMs = now;
	}
	// 0 when not showing.
	[[nodiscard]] float Alpha(int now) const {
		const int age = now - startMs;
		if (text.empty() || age < 0 || age >= ms)
			return 0.f;
		return age > ms - fadeMs ? static_cast<float>(ms - age) / static_cast<float>(fadeMs) : 1.f;
	}
};

// Keyboard focus (plan keyboard-menus): the rect a direction key moves to from rects[from], the nearest one whose
// centre lies that way (dx, dy: -1, 0 or 1, y up), by the distance between the centres along it plus twice the gap
// between the rects across it. -1 if none, or if from is out of range.
[[nodiscard]] int nearestRect(const std::vector<Rect>& rects, int from, int dx, int dy);

// ---- the UI scale (plan ui-scale) ----
// The player's size of the party bar and the screens in percent (Options, Settings::Display::uiScale), 100 at the
// start. Draws and hit tests both go through the mappings below, so they agree at any scale.
void setScale(int percent);
// The HUD's square canvas: its height, 100 at scale 100, taller for a smaller UI; its width in a resX x resY window.
[[nodiscard]] float hudCanvasH();
[[nodiscard]] float hudCanvasW(int resX, int resY);

// Part of a `canvasW` x `canvasH` layout (y up) seen in a resX x resY window: the canvas keeps its aspect ratio and
// is centred, the margins of a wider or taller window are added around it. For what shows with the party bar: a smaller
// UI scale adds margins; a larger one makes the bar larger and leaves the canvas what fits above the bar's message line
// (it fills the window's height at 100 already).
Rect visibleArea(float canvasW, float canvasH, int resX, int resY);
// The same for a page over the whole window, without the bar (the main menu, the party's creation, the loading screen):
// the 160 x 100 canvas, smaller below scale 100, never larger than the window.
[[nodiscard]] Rect pageArea(int resX, int resY);
// Window pixel (y down) -> canvas point inside `area`.
void toCanvas(const Rect& area, int resX, int resY, int mouseX, int mouseY, float& x, float& y);
// Canvas point inside `area` -> window pixel (y down), the nearest one: toCanvas the other way.
void toWindow(const Rect& area, int resX, int resY, float x, float y, int& mouseX, int& mouseY);

// ---- screen tabs ----
// The strip at the top right of the 160 x 100 canvas that switches between the in-game screens: one tile per screen
// with its icon and key, the open one red. Screens with it keep their title rule short (SCREEN_TABS_TITLE_REACH).
enum class ScreenTab : std::uint8_t { Inventory, Map, Journal, Skills };
constexpr int SCREEN_TAB_COUNT = 4;
constexpr float SCREEN_TABS_TITLE_REACH = 33.f;
Rect screenTabRect(int tab);
// -1 off the strip.
int screenTabAt(float x, float y);

// ---- info box (plans ui-tooltip, right-click-info) ----
// A short text on a linen label over everything, for the element under the pointer of a 160 x 100 screen
// (ui::info, ui_draw.h), shown only while the right button is held (MM6-8's way: no hover tooltips).
constexpr float INFO_GAP = 1.f; // between the anchor and the label
constexpr float INFO_PAD = 1.5f; // text to the label's edge, across
constexpr float INFO_LINE = 3.4f; // one line's height
constexpr float INFO_WRAP = 112.f; // a wider line wraps
constexpr float INFO_SIGN = 5.f; // a rune sign's side in the info box (plan letters-runes)...
constexpr float INFO_SIGN_BIG = 8.f; // ...the dominant one's
constexpr float INFO_SIGN_GAP = 0.8f; // between two signs, and above and below their row
constexpr int INFO_SIGNS_A_ROW = 12;
// The label's size for lines of text, the widest textW wide.
[[nodiscard]] inline float infoW(float textW) { return textW + 2 * INFO_PAD; }
[[nodiscard]] inline float infoH(int lines) { return static_cast<float>(lines) * INFO_LINE + 1.2f; }
// Where a w x h label for `anchor` goes: under it, centred; above it where that leaves the canvas; else right of it,
// else left of it; then moved inside the canvas.
[[nodiscard]] Rect infoRect(const Rect& anchor, float w, float h, const Rect& canvas = {0, 0, CANVAS_W, CANVAS_H});

// When the info box shows (plan right-click-info): from a right press meant for it until the release, or until the
// screen changes (a key, a left click); never on hover alone.
class InfoHold {
  public:
	void Press() { held_ = true; }
	void Release() { held_ = false; }
	// True when the element under the pointer (its text; empty: none) shows its box this frame.
	[[nodiscard]] bool Shows(const std::string& text) const { return held_ && !text.empty(); }
	[[nodiscard]] bool Held() const { return held_; }

  private:
	bool held_ = false;
};

// ---- the party bar (plan party-ui) ----
// The HUD over the 3D view, on the square canvas (hudCanvasW x hudCanvasH, beginSquareCanvas) whose width follows the
// window: one framed bar across the bottom; in it, kept together and centred (moved right where the hired help needs
// the room, plan spellbook-button-wider), the four portraits (each with its health and mana bars and its condition
// icon), the spellbook and the notes button, the compass over the minimap, its zoom, then the clock (plan time-of-day:
// its dial over the time, the food and gold counts above, plan hud-food-gold). A window too narrow for them shrinks the
// bar as a whole. The message line sits above the bar.
constexpr float PARTY_BAR_H = 21.f; // at scale 1
constexpr float PARTY_BAR_BAND = 2.f; // the ornament band along its top edge
constexpr int PARTY_SLOTS = 4;

struct PortraitSlot {
	Rect slot; // the whole slot: the hit area
	Rect face; // the portrait
	Rect health, mana; // the vertical bars right of it
	Rect icon; // the condition icon, in the face's top right corner
};

constexpr int HIRED_SLOTS = 4; // two rows of two: HIRELING_SLOTS and the quest followers (company, hirelings.h)

constexpr int HIRED_COLUMNS = 2;

struct PartyBarLayout {
	float scale = 1.f; // 1, less in a window too narrow for the parts
	Rect bar; // the whole width of the canvas, from its bottom
	Rect band; // the ornament band along the bar's top
	PortraitSlot slots[PARTY_SLOTS];
	Rect spellbook; // the button
	Rect notes; // the notes' button right of it (plan party-notes), half as wide
	Rect compass, minimap;
	// The minimap's zoom (plan minimap-zoom), a narrow column right of it: the magnifying glass, [+], [-] under it.
	Rect zoomGlass, zoomIn, zoomOut;
	Rect food, gold; // the counts above the clock (plan hud-food-gold): an icon left, the number right of it
	Rect dial; // the sundial (plan calendar): a stone dial seen aslant, the style's shadow on its hour lines
	Rect message; // the line above the bar, its text centred
	// The hired help's portraits (plan hirelings), drawn when there is any: smaller, in the bar left of the party's; in
	// a window too narrow for that (4:3) above the bar's left end. The third and fourth (plan fort-steward) a row
	// higher.
	Rect hired[HIRED_SLOTS];
	bool hiredAbove = false;
	[[nodiscard]] bool aboveBar(int slot) const { return hiredAbove || slot >= HIRED_COLUMNS; } // over the view
};

// The bar on a canvas `canvasW` wide (hudCanvasW).
[[nodiscard]] PartyBarLayout partyBar(float canvasW);
// A count as the bar shows it: the number, "1M+" from a million (plan hud-food-gold).
[[nodiscard]] std::string countText(int n);
// The slot under a canvas point; -1 for none.
[[nodiscard]] int portraitAt(const PartyBarLayout& layout, float x, float y);
// The hired help's slot under a canvas point, taken or not; -1 for none.
[[nodiscard]] int hirelingAt(const PartyBarLayout& layout, float x, float y);

// The message line: one line of text above the bar for an event ("Too far to jump", a pickup); a new message replaces
// the old one (an empty one clears it), it fades after a few seconds. Any system calls message(); the bar draws
// messageLine(). GameClock time.
constexpr int MESSAGE_MS = 4000;
constexpr int MESSAGE_FADE_MS = 1000;
void message(const std::string& text);
[[nodiscard]] const Toast& messageLine();

// ---- full screens (plan full-screen-screens) ----
// A screen (the character's, the spellbook, a building's) takes the whole window above the party bar, MM's way: no 3D
// view around it. Its frame runs to the window's edges and the bar's top; its 160 x 100 content stays centred at its
// scale, the margins of a wide or tall window its ground. The rect on the 160 x 100 canvas (visibleArea's units) of a
// resX x resY window.
[[nodiscard]] Rect screenArea(int resX, int resY);
// The party bar is never covered (user 2026-12-15; only the main menu and the party's creation hide it): a screen's
// parts (and a box over the view) stay above this height of the 160 x 100 canvas, the bar and its message line below.
constexpr float SCREEN_BOTTOM = 28.f;

// ---- the compass (plan party-ui) ----
// The heading clockwise from north, 0 to 360, of a camera yaw (anticlockwise from north, as Camera's).
[[nodiscard]] float headingOf(float yawDeg);
// A tick on the compass strip: `offset` -1 (the left end) to 1 (the right), the heading in the middle at 0.
struct CompassMark {
	float offset = 0.f;
	int degrees = 0; // 0 to 359, a multiple of COMPASS_TICK_DEG
};
constexpr float COMPASS_HALF_SPAN_DEG = 45.f; // the strip shows this far either side of the heading
constexpr int COMPASS_TICK_DEG = 15;
// The ticks within the strip, left to right.
[[nodiscard]] std::vector<CompassMark> compassMarks(float headingDeg);
// "N", "E", "S", "W" on the quarters, "NE" ... on the eighths; empty for the other ticks.
[[nodiscard]] std::string compassLabel(int degrees);

// ---- the spellbook (plan party-ui) ----
// The screen the spellbook button opens, on the 160 x 100 canvas: its page, empty until the magic plan, on the full
// screen's ground (screenArea).
// The spellbook (plan magic-normal-spells): its parchment page and the school bookmarks at its right; above the party
// bar and its message line.
constexpr Rect SPELLBOOK_PAGE = {17.f, 29.f, 127.f, 70.f};

} // namespace ui

// The gameplay status messages ("Gained 20 XP", "Found: Sword"): framed panels at the top centre of a square canvas
// 100 high (StatusBox::draw), each sized to its text, one line per '\n', stacked down from TOP (plan message-log).
// Each fades in, then out at the end of its time.
namespace StatusBox {
constexpr float CANVAS_H = 100.f;
constexpr float TOP = 86.f; // top edge of the first box
constexpr float GAP = 1.5f; // between stacked boxes
// The message's lines, without the empty ones at its end ("Now you are level 2\n").
[[nodiscard]] std::vector<std::string> SplitLines(const std::string& message);
// ageMs since it was shown, out of shownMs: 0 .. 1.
[[nodiscard]] float Alpha(int ageMs, int shownMs);
// sinceMs since it first showed, leftMs until its time runs out: 0 .. 1.
[[nodiscard]] float FadeAlpha(int sinceMs, int leftMs);
// The panel for `lines` lines, the widest textW wide, on a canvas canvasW wide, its top edge at top.
[[nodiscard]] ui::Rect Box(float canvasW, float textW, int lines, float top = TOP);
// Pen y of line i (from 0, the top one) in the box whose top edge is at top.
[[nodiscard]] float LineY(int i, float top = TOP);
} // namespace StatusBox

namespace PlayerHud {
// The health bar's lost part: after a hit it holds the old health for TRAIL_HOLD_MS, then drains down.
constexpr int TRAIL_HOLD_MS = 500; // the lost part stays this long after the last hit...
constexpr float TRAIL_DRAIN_PER_MS = 0.001f; // ...then drains at this ratio per ms
struct DamageTrail {
	bool started = false;
	float shown = 1.f; // the trail's end
	float last = 1.f; // health ratio of the last frame
	int hitMs = 0;
	int lastMs = 0;

	// The health ratio now (0..1), at GameClock time now: the trail's end.
	float update(float ratio, int now) {
		if (!started) {
			started = true;
			shown = last = ratio;
			lastMs = now;
		}
		if (ratio < last)
			hitMs = now;
		if (now - hitMs > TRAIL_HOLD_MS)
			shown -= TRAIL_DRAIN_PER_MS * static_cast<float>(now - lastMs);
		shown = std::max(shown, ratio); // a heal jumps past it
		last = ratio;
		lastMs = now;
		return shown;
	}
};
} // namespace PlayerHud

#endif
