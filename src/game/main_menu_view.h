#ifndef MAIN_MENU_VIEW_H
#define MAIN_MENU_VIEW_H

// The main menu (plan main-menu): drawn in the shared look (ui_draw.h) over the title's still of the village, or over
// the paused game; run at the title by RunTitleMenu, in the game as a Screen on the exploration's stack (Escape with no
// screen open). Its items, focus, pages and layout are GL-free (src/rules/main_menu.h). The settings it changes are
// applied here (ApplySettings) and written to settings.ini (core/settings_ini.h). Its Load and Save pages (plan
// save-load) show the slots with their pictures and the party's faces; the files are read and written by its owner
// (Exploration, main: src/game/saves.h).

#include "gl_window.h"
#include "options.h"
#include "portrait_pictures.h"
#include "screen.h"
#include "../core/settings_ini.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/game_state.h"
#include "../rules/main_menu.h"
#include "../audio/sound.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_events.h>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

// The settings in force: the picture's brightness, the volumes, VSync, the textures' filtering, the UI scale; the
// window's size and full screen when they differ from `before` (or always, without it).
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
	std::map<std::string, std::pair<std::int64_t, Texture>> pictures_; // a slot's picture by file, with its save's time
	PortraitPictures portraits_;

	void mainPage(const MainMenu& menu, const MainMenuLayout& l);
	void optionsPage(const MainMenu& menu, const MainMenuLayout& l);
	void confirmPage(const MainMenu& menu, const MainMenuLayout& l);
	void slotsPage(const MainMenu& menu, const MainMenuLayout& l);
	void slotDetails(const MainMenu& menu, const MainMenuLayout& l, const SlotInfo& slot);
	void namePage(const MainMenu& menu, const MainMenuLayout& l);
	void creditsPage(const MainMenu& menu, const MainMenuLayout& l);
	void creditsRow(const CreditsRow& row, const ui::Rect& r);
	void pageTitle(const MainMenuLayout& l, const char* text);
	[[nodiscard]] int picture(const std::string& path, std::int64_t savedAt); // its texture, 0: none
	// A button with its label; focused: the red tile.
	void button(const ui::Rect& r, const char* label, bool focused, bool enabled);
};

// A key or a click on the menu: what it asks the owner to do; the pointer's motion moves the focus; on the Name page
// the letters typed. The window's size in points (the events' coordinates).
MenuAction MenuEvent(MainMenu& menu, const SDL_Event& event, int windowW, int windowH);
// SDL's text input on while the Name page is up, off else.
void FollowTextInput(SDL_Window* window, const MainMenu& menu);

// The menu over the game (Escape with no screen open): Resume first; the world paused. Apply sets `settings` (and
// writes the file); New game and Exit, once confirmed, end the game: `ending` says which. Load and Save (plan
// save-load): the slot taken waits in `request` for the exploration, which loads it or saves into it.
class MainMenuScreen : public Screen {
  public:
	MainMenuScreen(const GlWindow& window, Settings& settings) : window_(window), settings_(settings) {}
	// Plan save-load: whether there is unsaved progress (New game, Exit, Load ask first), Save is allowed, a new save's
	// name.
	void open(bool unsaved, bool canSave, std::string defaultName);
	// The Load or Save taken (once): its action, the slot and the name typed.
	struct Request {
		MenuAction action = MenuAction::None;
		SlotInfo slot;
		std::string name;
	};
	[[nodiscard]] std::optional<Request> takeRequest() { return std::exchange(request_, std::nullopt); }
	// A load failed: the Load page again, saying why.
	void notice(std::string text);
	// Saved: the main page again, Resume focused, nothing unsaved (Exit asks nothing).
	void saved();
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override;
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
	std::optional<Request> request_;
};

// A save file read into a game (ReadSaveGame); null, `error` saying why, when it can't load.
using SaveLoader = std::function<std::unique_ptr<GameState>(const std::string& path, std::string& error)>;

// The main menu at the title, before the game: New game, Load (the game in `loaded`, read by `load`; one that can't
// load stays on the Load page, saying why) or Exit (also the window closed, a shot taken with --menu --shot: `status`
// the game's exit code). Apply sets `settings` and writes the file.
MenuAction RunTitleMenu(
	GlWindow& window,
	Settings& settings,
	const Options& o,
	int& status,
	const SaveLoader& load,
	std::unique_ptr<GameState>& loaded,
	Music& music // plan map-music: the menu's track
);

#endif
