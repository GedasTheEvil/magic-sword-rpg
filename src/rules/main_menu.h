#ifndef MAIN_MENU_H
#define MAIN_MENU_H

// The main menu (plan main-menu, design.md Main menu), GL-free: its items at the title and in the game, the keyboard
// focus, the Options page over the settings (core/settings_ini.h), the Load and Save pages over the save slots (plan
// save-load, save_slots.h) and the save's name, the questions (lose unsaved progress? overwrite?), the layout on the
// 160 x 100 canvas (y up) and what a key or a click does. src/game/main_menu_view.h draws it and runs it;
// tests/unit/main_menu_test.cpp checks it.

#include "credits_text.h"
#include "save_slots.h"
#include "../core/paths.h"
#include "../core/settings_ini.h"
#include "../core/ui_layout.h"
#include "../world/monster_row.h"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

enum class MenuItem : std::uint8_t { Resume, NewGame, Load, Save, Options, Credits, Exit };

// The Credits page shows this many rows at a time (plan credits).
constexpr int CREDITS_SHOWN = 16;
// A save's name: at most this many letters (the Name page).
constexpr size_t SAVE_NAME_LETTERS = 30;

struct MenuEntry {
	MenuItem item;
	const char* label;
	bool enabled;
};
// At the title: New game, Load, Save, Options, Credits, Exit; in the game Resume first. Save only in the game while
// `canSave` (the party not down).
[[nodiscard]] std::vector<MenuEntry> menuEntries(bool inGame, bool canSave = true);

// The Options page's tabs (plan graphics-options), each with its rows.
enum class OptionTab : std::uint8_t { Graphics, Sound, Controls };
constexpr int OPTION_TABS = 3;
[[nodiscard]] const char* tabLabel(OptionTab tab);

// The rows of all the tabs, each stepped by Left / Right (or its < > tiles); Apply and Back follow a tab's. A new row:
// its name here and its entry in OPTIONS (main_menu.cpp): the tab, the label, the Settings field, its steps.
enum class OptionRow : std::uint8_t {
	FullScreen,
	Resolution,
	Brightness,
	UiScale,
	Vsync,
	TextureFiltering,
	ShowFps,
	EffectsVolume,
	MusicVolume,
	MouseSensitivity,
	InvertMouse,
	AlwaysRun
};
constexpr int VOLUME_STEP = 10;
constexpr int SENSITIVITY_STEP = 10;
constexpr int BRIGHTNESS_STEP = 5;
constexpr int UI_SCALE_STEP = 10;
// A tab's rows, from the top.
[[nodiscard]] std::vector<OptionRow> optionRows(OptionTab tab);
[[nodiscard]] const char* optionLabel(OptionRow row);
[[nodiscard]] std::string optionValue(const Settings& settings, OptionRow row);
// One step up (+1) or down (-1), within its range (a switch flips); the resolution through `sizes`.
void stepOption(Settings& settings, OptionRow row, int step, const std::vector<WindowSize>& sizes);

// Slots: Load's or Save's list; Name: the save's name typed; Credits: content/credits.txt, scrolled.
enum class MenuPage : std::uint8_t { Main, Options, Confirm, Slots, Name, Credits };
// What the menu asks its owner to do. Load: the chosen slot's file (MainMenu::chosenSlot); Save: into it, named
// MainMenu::typed.
enum class MenuAction : std::uint8_t { None, Resume, NewGame, Exit, Apply, Load, Save };

struct MainMenu {
	bool inGame = false;
	MenuPage page = MenuPage::Main;
	// Main: the entry; Options: a row of the tab, then Apply, then Back (optionApply, optionBack); Confirm: 0 Yes, 1
	// No; Slots: a slot's row, then Back (slotsBack); Name: 0 Save, 1 Back.
	int focus = 0;
	MenuItem asking = MenuItem::Exit; // what the Confirm page asks about: New game, Exit, Load or Save (overwrite)
	OptionTab tab = OptionTab::Graphics; // the Options page's, the first when it opens
	Settings applied; // the owner's settings: the Options page starts from them, Apply sets them
	Settings settings; // the Options page's copy, being changed
	std::vector<WindowSize> sizes; // the resolutions offered (windowSizes)
	// Plan save-load, set by the owner: progress since the last save or load (New game, Exit and Load ask first, in the
	// game only), Save allowed, the saves folder, a new save's name (defaultSaveName).
	bool unsaved = false;
	bool canSave = false;
	std::string savesDir;
	std::string defaultName;
	bool saving = false; // the Slots page is Save's (else Load's)
	std::vector<SlotInfo> slots; // the Slots page's rows (listSlots)
	int chosen = -1; // the row taken on the Slots page
	std::string typed; // the Name page's name
	std::string notice; // a line under the slots ("Can't load: ..."), the owner's
	// Plan credits: the file, read when its page is opened; the first row shown.
	std::string creditsPath = CONTENT_DIR "credits.txt";
	std::vector<CreditsRow> credits;
	int scroll = 0;
};
// The Options page's Apply and Back: after the tab's rows.
[[nodiscard]] inline int optionApply(const MainMenu& menu) { return static_cast<int>(optionRows(menu.tab).size()); }
[[nodiscard]] inline int optionBack(const MainMenu& menu) { return optionApply(menu) + 1; }

// The main page, the first enabled entry focused; Options over `applied`, the resolutions `sizes`.
[[nodiscard]] MainMenu openMenu(bool inGame, const Settings& applied, std::vector<WindowSize> sizes);
// The Slots page's Back: after the rows.
[[nodiscard]] inline int slotsBack(const MainMenu& menu) { return static_cast<int>(menu.slots.size()); }
// The slot taken (Load, Save); null before one is.
[[nodiscard]] const SlotInfo* chosenSlot(const MainMenu& menu);
// The Name page: letters typed (UTF-8; what the fonts draw, up to SAVE_NAME_LETTERS), the last one erased.
void typeSaveName(MainMenu& menu, std::string_view text);
void eraseSaveName(MainMenu& menu);

// The Credits page `rows` down (up: negative), between its ends.
void scrollCredits(MainMenu& menu, int rows);

enum class MenuKey : std::uint8_t { Up, Down, Left, Right, Enter, Back, NextTab, PreviousTab };
// Up / Down move the focus (past the greyed entries and slots, round the ends), Left / Right step an option row (or
// move between Yes / No, Apply / Back, Save / Back), Enter takes the focused part, Back (Escape) goes back a page:
// from the main page in the game it resumes. The Credits page: Up / Down scroll, Enter and Back leave it, as does a
// click anywhere. Load: a slot taken loads (asking first in the game when there is unsaved progress); Save: a slot
// taken asks its name (the old one, or defaultName), then saves (asking first over a used slot). NextTab / PreviousTab
// turn the Options page's tab, round the ends, its first row focused. Apply (the page stays): `applied` holds every
// tab's settings, for the owner to take; Back drops what was not applied, on any tab.
MenuAction menuKey(MainMenu& menu, MenuKey key);

struct OptionRowRects {
	ui::Rect label, value, lower, raise;
};
struct MainMenuLayout {
	ui::Rect title; // the game's name (main page) or the page's title
	ui::Rect panel; // the framed panel under the page's parts
	std::vector<ui::Rect> buttons; // main page: one per entry
	std::array<ui::Rect, OPTION_TABS> tabs{}; // Options page
	std::vector<OptionRowRects> rows; // Options page: one per row of the tab
	ui::Rect apply, back; // Options page
	ui::Rect question, yes, no; // Confirm page
	// Slots page: a row per slot, the chosen one's picture, its name, place and times, the party's portraits, the
	// notice line.
	std::vector<ui::Rect> slotRows;
	ui::Rect picture, slotName, slotPlace, slotTimes, notice;
	std::array<ui::Rect, PARTY_SIZE> portraits{};
	ui::Rect nameField, save; // Name page (and back)
	ui::Rect text; // Credits page: CREDITS_SHOWN rows (and back)
};
[[nodiscard]] MainMenuLayout mainMenuLayout(const MainMenu& menu);

// The part under a canvas point: the focus it takes (-1: none) and, on an option's < or > tile, the step; on an
// Options tab its number (else -1).
struct MenuHit {
	int focus = -1;
	int step = 0;
	int tab = -1;
};
[[nodiscard]] MenuHit menuAt(const MainMenu& menu, const MainMenuLayout& layout, float x, float y);
// The pointer moved: the hit part takes the focus (a greyed entry does not).
void menuHover(MainMenu& menu, const MenuHit& hit);
// A left click: a tab opened, else the hit part focused, then stepped (< >) or taken (as Enter).
MenuAction menuClick(MainMenu& menu, const MenuHit& hit);

#endif
