#ifndef LINK_SCREENS_H
#define LINK_SCREENS_H

// The screens a link opens (plan map-links): a building's screen behind its door (a stub until the building table's
// plan: its name, a picture, Leave) and the travel prompt at a region's edge ("Travel to X? It takes N days.", Yes,
// No). Both hold the party still. The layout is GL-free (ui::dialogLayout, src/core/dialog_layout.h); this draws it
// with the ui parts (ui_draw.h) and reads its keys and clicks.

#include "../core/dialog_layout.h"
#include "../render/font.h"
#include "../render/ui_draw.h"
#include "../world/links.h"
#include <SDL3/SDL_events.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class LinkScreens {
  public:
	void openBuilding(const std::string& id);
	void askTravel(const Trip& trip);
	[[nodiscard]] bool open() const { return kind_ != Kind::None; }
	[[nodiscard]] bool travelPrompt() const { return kind_ == Kind::Travel; }
	// A building's screen: it takes the window above the party bar (plan full-screen-screens).
	[[nodiscard]] bool fullScreen() const { return kind_ == Kind::Building; }
	// An event while open: Escape (and N) close it, Enter, F and Y take the first option, a click an option. The trip
	// when the prompt's Yes is taken.
	std::optional<Trip> handle(const SDL_Event& event, int windowW, int windowH);
	// Option `option` taken (0: the first: Leave, Yes); the trip for the prompt's Yes.
	std::optional<Trip> choose(int option);
	// Over the frame in a resX x resY window; `mouse` (for the hover) in window points of a windowW x windowH window,
	// none in free look.
	void draw(int resX, int resY, std::optional<ui::Point> mouse, int windowW, int windowH);

  private:
	enum class Kind : std::uint8_t { None, Building, Travel };
	Kind kind_ = Kind::None;
	std::string title_, text_;
	std::vector<std::string> options_;
	Trip trip_;
	Font titleFont_, heading_, body_, small_;
	int fontGeneration_ = -1;

	[[nodiscard]] ui::DialogLayout layout() const;
};

#endif
