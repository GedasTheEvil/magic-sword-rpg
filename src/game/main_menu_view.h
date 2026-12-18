#ifndef MAIN_MENU_VIEW_H
#define MAIN_MENU_VIEW_H

// The main menu (plan main-menu): drawn in the shared look (ui_draw.h) over the title's still of the village, or over
// the paused game; run at the title by RunTitleMenu, in the game as a Screen on the exploration's stack (Escape with no
// screen open). Its items, focus, pages and layout are GL-free (src/rules/main_menu.h). The settings it changes are
// applied here (ApplySettings) and written to settings.ini (core/settings_ini.h).

#include "gl_window.h"
#include "options.h"
#include "screen.h"
#include "../core/settings_ini.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/main_menu.h"
#include <SDL3/SDL_events.h>
#include <optional>

// The settings in force: the picture's brightness, the volumes; the window's size and full screen when they differ
// from `before` (or always, without it).
void ApplySettings(const GlWindow& window, const Settings& settings, const Settings* before);
// The resolutions Options offers on the window's display (windowSizes).
[[nodiscard]] std::vector<WindowSize> WindowSizesFor(const GlWindow& window);

class MainMenuView {
  public:
	// Over the whole resX x resY window: at the title over the village's still, in the game over what is drawn (the
	// paused view, darkened). Its textures go with it: destroy it before the GL context.
	void draw(const MainMenu& menu, int resX, int resY);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	Texture still_;
	bool loaded_ = false;

	void mainPage(const MainMenu& menu, const MainMenuLayout& l);
	void optionsPage(const MainMenu& menu, const MainMenuLayout& l);
	void confirmPage(const MainMenu& menu, const MainMenuLayout& l);
	// A button with its label; focused: the red tile.
	void button(const ui::Rect& r, const char* label, bool focused, bool enabled);
};

// A key or a click on the menu: what it asks the owner to do; the pointer's motion moves the focus. The window's size
// in points (the events' coordinates).
MenuAction MenuEvent(MainMenu& menu, const SDL_Event& event, int windowW, int windowH);

// The menu over the game (Escape with no screen open): Resume first; the world paused. Apply sets `settings` (and
// writes the file); New game and Exit, once confirmed, end the game: `ending` says which.
class MainMenuScreen : public Screen {
  public:
	MainMenuScreen(const GlWindow& window, Settings& settings) : window_(window), settings_(settings) {}
	void open();
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override { open_ = false; }
	[[nodiscard]] const char* name() const override { return "menu"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool fullScreen() const override { return false; } // over the paused view
	[[nodiscard]] bool needsPointer() const override { return true; }
	// New game or Exit chosen and confirmed: the game ends; none while it goes on.
	[[nodiscard]] std::optional<MenuAction> ending() const { return ending_; }

  private:
	const GlWindow& window_;
	Settings& settings_;
	MainMenu menu_;
	MainMenuView view_;
	bool open_ = false;
	std::optional<MenuAction> ending_;
};

// The main menu at the title, before the game: New game or Exit (also the window closed, a shot taken with --menu
// --shot: `status` the game's exit code). Apply sets `settings` and writes the file.
MenuAction RunTitleMenu(GlWindow& window, Settings& settings, const Options& o, int& status);

#endif
