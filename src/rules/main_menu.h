#ifndef MAIN_MENU_H
#define MAIN_MENU_H

// The main menu (plan main-menu, design.md Main menu), GL-free: its items at the title and in the game, the keyboard
// focus, the Options page over the settings (core/settings_ini.h), the "lose unsaved progress?" question, the layout on
// the 160 x 100 canvas (y up) and what a key or a click does. src/game/main_menu_view.h draws it and runs it;
// tests/unit/main_menu_test.cpp checks it.

#include "../core/settings_ini.h"
#include "../core/ui_layout.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

enum class MenuItem : std::uint8_t { Resume, NewGame, Load, Save, Options, Credits, Exit };

// Greyed out (not selectable, skipped by the arrows) until their plans flip them: save-load, credits.
constexpr bool LOAD_ENABLED = false;
constexpr bool SAVE_ENABLED = false;
constexpr bool CREDITS_ENABLED = false;

struct MenuEntry {
	MenuItem item;
	const char* label;
	bool enabled;
};
// At the title: New game, Load, Save, Options, Credits, Exit; in the game Resume first.
[[nodiscard]] std::vector<MenuEntry> menuEntries(bool inGame);

// The Options page's rows, each stepped by Left / Right (or its < > tiles); Apply and Back follow them.
enum class OptionRow : std::uint8_t {
	EffectsVolume,
	MusicVolume,
	MouseSensitivity,
	InvertMouse,
	AlwaysRun,
	FullScreen,
	Resolution,
	Brightness
};
constexpr int OPTION_ROWS = 8;
constexpr int VOLUME_STEP = 10;
constexpr int SENSITIVITY_STEP = 10;
constexpr int BRIGHTNESS_STEP = 5;
[[nodiscard]] const char* optionLabel(OptionRow row);
[[nodiscard]] std::string optionValue(const Settings& settings, OptionRow row);
// One step up (+1) or down (-1), within its range (a switch flips); the resolution through `sizes`.
void stepOption(Settings& settings, OptionRow row, int step, const std::vector<WindowSize>& sizes);

enum class MenuPage : std::uint8_t { Main, Options, Confirm };
// What the menu asks its owner to do.
enum class MenuAction : std::uint8_t { None, Resume, NewGame, Exit, Apply };

struct MainMenu {
	bool inGame = false;
	MenuPage page = MenuPage::Main;
	// Main: the entry; Options: a row (0 to OPTION_ROWS - 1), then Apply, then Back; Confirm: 0 Yes, 1 No.
	int focus = 0;
	MenuItem asking = MenuItem::Exit; // what the Confirm page asks about: New game or Exit
	Settings applied; // the owner's settings: the Options page starts from them, Apply sets them
	Settings settings; // the Options page's copy, being changed
	std::vector<WindowSize> sizes; // the resolutions offered (windowSizes)
};
constexpr int OPTION_APPLY = OPTION_ROWS;
constexpr int OPTION_BACK = OPTION_ROWS + 1;

// The main page, the first enabled entry focused; Options over `applied`, the resolutions `sizes`.
[[nodiscard]] MainMenu openMenu(bool inGame, const Settings& applied, std::vector<WindowSize> sizes);

enum class MenuKey : std::uint8_t { Up, Down, Left, Right, Enter, Back };
// Up / Down move the focus (past the greyed entries, round the ends), Left / Right step an option row (or move between
// Yes / No, Apply / Back), Enter takes the focused part, Back (Escape) goes back a page: from the main page in the game
// it resumes. Apply (the page stays): `applied` holds the page's settings, for the owner to take; Back drops what was
// not applied.
MenuAction menuKey(MainMenu& menu, MenuKey key);

struct OptionRowRects {
	ui::Rect label, value, lower, raise;
};
struct MainMenuLayout {
	ui::Rect title; // the game's name (main page) or the page's title
	ui::Rect panel; // the framed panel under the page's parts
	std::vector<ui::Rect> buttons; // main page: one per entry
	std::array<OptionRowRects, OPTION_ROWS> rows{}; // Options page
	ui::Rect apply, back; // Options page
	ui::Rect question, yes, no; // Confirm page
};
[[nodiscard]] MainMenuLayout mainMenuLayout(const MainMenu& menu);

// The part under a canvas point: the focus it takes (-1: none) and, on an option's < or > tile, the step.
struct MenuHit {
	int focus = -1;
	int step = 0;
};
[[nodiscard]] MenuHit menuAt(const MainMenu& menu, const MainMenuLayout& layout, float x, float y);
// The pointer moved: the hit part takes the focus (a greyed entry does not).
void menuHover(MainMenu& menu, const MenuHit& hit);
// A left click: the hit part focused, then stepped (< >) or taken (as Enter).
MenuAction menuClick(MainMenu& menu, const MenuHit& hit);

#endif
