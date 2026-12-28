#ifndef SCREEN_H
#define SCREEN_H

// The screens over the game (plan architecture-game-state, step 5): a building's screen, a talk, the travel prompt,
// the rest screen, the character's screen, the spellbook. Each one open takes the events it wants (the rest go to the
// exploration's input, Exploration::handle in src/game/exploration.cpp) and holds the world still; the stack holds them
// in a fixed order: the first open one is the top. A new screen (the main menu, a shop) is a new Screen added to the
// stack.

#include "../core/scenario_script.h"
#include "../core/ui_layout.h"
#include "../render/ui_draw.h"
#include "../world/links.h"
#include <SDL3/SDL_events.h>
#include <optional>
#include <string>
#include <vector>

// What a screen sees of the window and the pointer, and what it hands back.
struct ScreenContext {
	int windowW = 1, windowH = 1; // the window in points: the events' coordinates
	int resX = 1, resY = 1; // in pixels: the drawing
	ui::Point mouse{0.f, 0.f}; // the pointer in window points
	bool pointer = false; // the mouse is a pointer (the fixed camera mode, not looking round)
	bool freeLook = false; // the mouse turns the view (it lets the pointer go while a screen needs it)
	std::optional<Trip> trip; // out: a trip chosen (plan map-links)

	// A window point on the party bar's canvas (the square canvas, ui::hudCanvasH high).
	[[nodiscard]] ui::Point barPoint(float mx, float my) const;
	// A window point on the 160 x 100 canvas of the screens.
	[[nodiscard]] ui::Point screenPoint(float mx, float my) const;
	// The party bar's layout in the window.
	[[nodiscard]] ui::PartyBarLayout barLayout() const;
	// The pointer for a screen that needs it (in free look too); none while the right button looks round.
	[[nodiscard]] std::optional<ui::Point> pointerAt() const {
		return pointer || freeLook ? std::optional<ui::Point>(mouse) : std::nullopt;
	}
};

// A part of a screen's 160 x 100 canvas as a tile a script clicks by name (plan scenario-click-tile).
[[nodiscard]] script::Tile
screenTile(std::string title, std::vector<std::string> names, const ui::Rect& r, int windowW, int windowH);

class Screen {
  public:
	Screen() = default;
	Screen(const Screen&) = delete;
	Screen& operator=(const Screen&) = delete;
	Screen(Screen&&) = delete;
	Screen& operator=(Screen&&) = delete;
	virtual ~Screen() = default;

	[[nodiscard]] virtual bool isOpen() const = 0;
	virtual void close() = 0;
	// The scenario runner's `screen` while it is the top (docs/testing.md).
	[[nodiscard]] virtual const char* name() const = 0;
	// An event while it is open and the top: true when taken.
	virtual bool handle(const SDL_Event& event, ScreenContext& c) = 0;
	// Each frame while open.
	virtual void update(float /*seconds*/) {}
	// Each frame while open and a full screen, before the party bar: what stands behind it all (no 3D view does).
	virtual void drawGround(const ScreenContext& c) { ui::screenGround(c.resX, c.resY); }
	// Each frame while open, after the party bar.
	virtual void draw(const ScreenContext& /*c*/) {}
	// The party and the world stand still while it is open.
	[[nodiscard]] virtual bool holdsWorld() const { return true; }
	// It takes the window above the party bar: no 3D view behind it (plan full-screen-screens).
	[[nodiscard]] virtual bool fullScreen() const { return true; }
	// It needs the pointer: free look lets it go while it is open (plans village-npcs, village-walkers).
	[[nodiscard]] virtual bool needsPointer() const { return false; }
	// It shows its own info boxes: the party bar's (a portrait's, the buffs) stay off while it is open.
	[[nodiscard]] virtual bool ownsInfo() const { return false; }
};

class ScreenStack {
  public:
	// In order: the first added is the topmost when open.
	void add(Screen& screen) { screens_.push_back(&screen); }
	// The open screen that takes the events; null: none, the exploration's.
	[[nodiscard]] Screen* top() const;
	[[nodiscard]] bool holdsWorld() const;
	[[nodiscard]] bool fullScreen() const;
	[[nodiscard]] bool needsPointer() const;
	[[nodiscard]] bool ownsInfo() const;
	void update(float seconds) const;
	// The ground of the topmost open full screen.
	void drawGround(const ScreenContext& c) const;
	// The open ones, the lowest first.
	void draw(const ScreenContext& c) const;

  private:
	std::vector<Screen*> screens_;
};

#endif
