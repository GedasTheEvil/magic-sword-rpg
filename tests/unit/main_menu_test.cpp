// The main menu (plan main-menu): its items at the title and in the game, the greyed ones skipped by the arrows and
// refused by a click, the "lose unsaved progress?" question in the game (plan save-load: only with unsaved progress),
// the Options page's steps, Apply and Back, the Load and Save pages (plan save-load: the slots, the name, overwrite
// asked), and the layout: every part on the canvas, apart, a click on its centre hits it.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/main_menu.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
#include "../../src/world/monster_row.h"
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

using ui::Rect;

namespace {
const std::vector<WindowSize> SIZES = windowSizes(1920, 1080);

MenuItem focused(const MainMenu& m) { return menuEntries(m.inGame)[static_cast<size_t>(m.focus)].item; }

MenuAction clickCentre(MainMenu& m, const Rect& r) {
	return menuClick(m, menuAt(m, mainMenuLayout(m), r.cx(), r.cy()));
}

// The row's tab opened and the row focused; its number on the tab.
int focusRow(MainMenu& m, OptionRow row) {
	for (int t = 0; t < OPTION_TABS; t++) {
		const std::vector<OptionRow> rows = optionRows(static_cast<OptionTab>(t));
		if (const auto it = std::ranges::find(rows, row); it != rows.end()) {
			m.tab = static_cast<OptionTab>(t);
			m.focus = static_cast<int>(it - rows.begin());
		}
	}
	return m.focus;
}

void checkOnCanvasApart(const std::vector<Rect>& rects) {
	constexpr Rect CANVAS = {0, 0, ui::CANVAS_W, ui::CANVAS_H};
	for (size_t a = 0; a < rects.size(); a++) {
		CAPTURE(a);
		CHECK(rects[a].within(CANVAS));
		for (size_t b = a + 1; b < rects.size(); b++)
			CHECK_FALSE(rects[a].overlaps(rects[b]));
	}
}
} // namespace

TEST_CASE("main menu: the items at the title and in the game") {
	std::vector<MenuItem> title, game;
	for (const MenuEntry& e : menuEntries(false))
		title.push_back(e.item);
	for (const MenuEntry& e : menuEntries(true))
		game.push_back(e.item);
	using enum MenuItem;
	CHECK(title == std::vector{NewGame, Load, Save, Options, Credits, Exit});
	CHECK(game == std::vector{Resume, NewGame, Load, Save, Options, Credits, Exit});
	for (const MenuEntry& e : menuEntries(true))
		CHECK(e.enabled);
	for (const MenuEntry& e : menuEntries(false)) // nothing to save at the title
		CHECK(e.enabled == (e.item != Save));
	for (const MenuEntry& e : menuEntries(true, false)) // the party down
		CHECK(e.enabled == (e.item != Save));
	CHECK(focused(openMenu(false, {}, SIZES)) == NewGame);
	CHECK(focused(openMenu(true, {}, SIZES)) == Resume);
}

TEST_CASE("main menu: the arrows skip the greyed items, round the ends") {
	MainMenu m = openMenu(false, {}, SIZES);
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::Load);
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::Options); // past Save
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::Credits);
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::Exit);
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::NewGame);
	menuKey(m, MenuKey::Up);
	CHECK(focused(m) == MenuItem::Exit);
}

TEST_CASE("main menu: a greyed item takes neither the hover nor a click") {
	MainMenu m = openMenu(false, {}, SIZES);
	const MainMenuLayout l = mainMenuLayout(m);
	menuHover(m, menuAt(m, l, l.buttons[2].cx(), l.buttons[2].cy())); // Save
	CHECK(focused(m) == MenuItem::NewGame);
	CHECK(clickCentre(m, l.buttons[2]) == MenuAction::None);
	CHECK(m.page == MenuPage::Main);
}

TEST_CASE("main menu: at the title New game and Exit act at once") {
	MainMenu m = openMenu(false, {}, SIZES);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::NewGame);
	CHECK(clickCentre(m, mainMenuLayout(m).buttons.back()) == MenuAction::Exit);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None); // Escape at the title does not quit
}

TEST_CASE("main menu: in the game Exit and New game ask first with unsaved progress, No the default") {
	MainMenu m = openMenu(true, {}, SIZES);
	CHECK(clickCentre(m, mainMenuLayout(m).buttons.back()) == MenuAction::Exit); // just saved: no question
	m.unsaved = true;
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::Resume);
	CHECK(clickCentre(m, mainMenuLayout(m).buttons.back()) == MenuAction::None);
	CHECK(m.page == MenuPage::Confirm);
	CHECK(m.asking == MenuItem::Exit);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None); // No
	CHECK(m.page == MenuPage::Main);
	CHECK(focused(m) == MenuItem::Exit);
	menuKey(m, MenuKey::Enter);
	menuKey(m, MenuKey::Left);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::Exit);

	m = openMenu(true, {}, SIZES);
	m.unsaved = true;
	menuKey(m, MenuKey::Down);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None);
	CHECK(m.asking == MenuItem::NewGame);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None);
	CHECK(focused(m) == MenuItem::NewGame);
	menuKey(m, MenuKey::Enter);
	CHECK(clickCentre(m, mainMenuLayout(m).yes) == MenuAction::NewGame);
}

TEST_CASE("main menu: Options steps its rows; Apply takes them, Back drops the rest") {
	MainMenu m = openMenu(false, {}, SIZES);
	menuKey(m, MenuKey::Down);
	menuKey(m, MenuKey::Down); // past Load
	menuKey(m, MenuKey::Enter);
	REQUIRE(m.page == MenuPage::Options);
	focusRow(m, OptionRow::EffectsVolume);
	menuKey(m, MenuKey::Left);
	CHECK(m.settings.sound.effects == 100 - VOLUME_STEP);
	menuKey(m, MenuKey::Right);
	menuKey(m, MenuKey::Right);
	CHECK(m.settings.sound.effects == 100); // the end kept
	focusRow(m, OptionRow::Brightness);
	menuKey(m, MenuKey::Right);
	CHECK(optionValue(m.settings, OptionRow::Brightness) == "105%");
	focusRow(m, OptionRow::InvertMouse);
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings.mouse.invertY);
	focusRow(m, OptionRow::AlwaysRun); // plan always-run
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings.controls.alwaysRun);
	CHECK(optionValue(m.settings, OptionRow::AlwaysRun) == "On");
	const int resolution = focusRow(m, OptionRow::Resolution);
	const MainMenuLayout l = mainMenuLayout(m);
	CHECK(clickCentre(m, l.rows[static_cast<size_t>(resolution)].raise) == MenuAction::None);
	CHECK(m.settings.display.width == 1366);
	CHECK(clickCentre(m, l.apply) == MenuAction::Apply);
	CHECK(m.page == MenuPage::Options);
	CHECK(m.applied.display.width == 1366);
	CHECK(m.applied.mouse.invertY);
	menuKey(m, MenuKey::Up); // from Apply to the last row
	CHECK(m.focus == optionApply(m) - 1);
	focusRow(m, OptionRow::Brightness);
	menuKey(m, MenuKey::Left);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None);
	CHECK(focused(m) == MenuItem::Options);
	CHECK(m.applied.display.brightness == 105); // the step after Apply dropped
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings == m.applied);
}

// Plan graphics-options.
TEST_CASE("options tabs: by keys and clicks, the first row focused; Apply and Back over all of them") {
	MainMenu m = openMenu(false, {}, SIZES);
	menuKey(m, MenuKey::NextTab); // nothing on the main page
	CHECK(m.page == MenuPage::Main);
	CHECK(focused(m) == MenuItem::NewGame);
	m.focus = 3;
	menuKey(m, MenuKey::Enter);
	REQUIRE(m.page == MenuPage::Options);
	CHECK(m.tab == OptionTab::Graphics);
	menuKey(m, MenuKey::Enter); // full screen
	menuKey(m, MenuKey::Down);
	menuKey(m, MenuKey::NextTab);
	CHECK(m.tab == OptionTab::Sound);
	CHECK(m.focus == 0);
	menuKey(m, MenuKey::Left); // the sound volume
	menuKey(m, MenuKey::NextTab);
	CHECK(m.tab == OptionTab::Controls);
	menuKey(m, MenuKey::NextTab); // round the end
	CHECK(m.tab == OptionTab::Graphics);
	menuKey(m, MenuKey::PreviousTab);
	CHECK(m.tab == OptionTab::Controls);
	CHECK(m.applied == Settings{});
	const Settings changed = m.settings;
	CHECK(changed.display.fullscreen);
	CHECK(changed.sound.effects == 100 - VOLUME_STEP);
	for (int t = 0; t < OPTION_TABS; t++) {
		CHECK(clickCentre(m, mainMenuLayout(m).tabs[static_cast<size_t>(t)]) == MenuAction::None);
		CHECK(m.tab == static_cast<OptionTab>(t));
	}
	CHECK(m.settings == changed);
	CHECK(clickCentre(m, mainMenuLayout(m).apply) == MenuAction::Apply); // from another tab
	CHECK(m.applied == changed);
	menuKey(m, MenuKey::PreviousTab);
	menuKey(m, MenuKey::Left);
	menuKey(m, MenuKey::PreviousTab);
	CHECK(clickCentre(m, mainMenuLayout(m).back) == MenuAction::None);
	CHECK(m.applied == changed);
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings == changed); // the other tab's step dropped
	CHECK(m.tab == OptionTab::Graphics);
}

TEST_CASE("options tabs: every row on one tab, labelled; VSync and the texture filtering step (graphics-options)") {
	size_t rows = 0;
	for (int t = 0; t < OPTION_TABS; t++)
		for (const OptionRow row : optionRows(static_cast<OptionTab>(t))) {
			rows++;
			CHECK_FALSE(std::string(optionLabel(row)).empty());
			CHECK_FALSE(optionValue({}, row).empty());
		}
	CHECK(rows == static_cast<size_t>(OptionRow::AlwaysRun) + 1);
	Settings s;
	stepOption(s, OptionRow::Vsync, 1, SIZES);
	CHECK_FALSE(s.graphics.vsync);
	std::vector<std::string> seen;
	for (int i = 0; i < 5; i++) {
		seen.push_back(optionValue(s, OptionRow::TextureFiltering));
		stepOption(s, OptionRow::TextureFiltering, -1, SIZES);
	}
	CHECK(seen == std::vector<std::string>{"8x", "4x", "2x", "Off", "Off"});
	CHECK(s.graphics.anisotropy == 1);
	stepOption(s, OptionRow::TextureFiltering, 1, SIZES);
	CHECK(s.graphics.anisotropy == 2);
	s.graphics.anisotropy = 8;
	stepOption(s, OptionRow::TextureFiltering, 1, SIZES);
	CHECK(s.graphics.anisotropy == 8);
}

TEST_CASE("options: the UI scale steps by 10 between its ends, on the Graphics tab (plan ui-scale)") {
	Settings s;
	stepOption(s, OptionRow::UiScale, 1, SIZES);
	CHECK(optionValue(s, OptionRow::UiScale) == "110%");
	for (int i = 0; i < 10; i++)
		stepOption(s, OptionRow::UiScale, 1, SIZES);
	CHECK(s.display.uiScale == MAX_UI_SCALE);
	for (int i = 0; i < 10; i++)
		stepOption(s, OptionRow::UiScale, -1, SIZES);
	CHECK(s.display.uiScale == MIN_UI_SCALE);
	CHECK(std::ranges::contains(optionRows(OptionTab::Graphics), OptionRow::UiScale));
}

TEST_CASE("options: Show FPS is off at the start and flips, on the Graphics tab (plan perf-tools)") {
	Settings s;
	CHECK(optionValue(s, OptionRow::ShowFps) == "Off");
	stepOption(s, OptionRow::ShowFps, 1, SIZES);
	CHECK(s.graphics.showFps);
	CHECK(std::ranges::contains(optionRows(OptionTab::Graphics), OptionRow::ShowFps));
}

TEST_CASE("main menu: the resolution steps through the sizes from any size") {
	Settings s;
	s.display.width = 1300;
	s.display.height = 740;
	stepOption(s, OptionRow::Resolution, 1, SIZES);
	CHECK(s.display.width == 1366);
	stepOption(s, OptionRow::Resolution, -1, SIZES);
	stepOption(s, OptionRow::Resolution, -1, SIZES);
	CHECK(s.display.width == 1024);
	stepOption(s, OptionRow::Resolution, -1, SIZES);
	CHECK(s.display.width == 1024);
}

TEST_CASE("main menu: every page's parts on the canvas and apart") {
	for (const bool inGame : {false, true}) {
		MainMenu m = openMenu(inGame, {}, SIZES);
		MainMenuLayout l = mainMenuLayout(m);
		std::vector<Rect> parts = l.buttons;
		parts.push_back(l.title);
		checkOnCanvasApart(parts);
		for (const Rect& b : l.buttons)
			CHECK(b.within(l.panel));
	}
	MainMenu m = openMenu(true, {}, SIZES);
	m.page = MenuPage::Options;
	MainMenuLayout l;
	std::vector<Rect> parts;
	for (int t = 0; t < OPTION_TABS; t++) {
		m.tab = static_cast<OptionTab>(t);
		l = mainMenuLayout(m);
		parts = {l.title, l.apply, l.back};
		parts.insert(parts.end(), l.tabs.begin(), l.tabs.end());
		for (const OptionRowRects& r : l.rows)
			parts.insert(parts.end(), {r.label, r.lower, r.value, r.raise});
		checkOnCanvasApart(parts);
		for (const Rect& r : parts)
			CHECK(r.within(l.panel));
	}
	m.page = MenuPage::Confirm;
	l = mainMenuLayout(m);
	checkOnCanvasApart({l.question, l.yes, l.no});
	m.page = MenuPage::Slots;
	m.slots.resize(QUICK_SLOT + 1); // the most Load lists
	l = mainMenuLayout(m);
	parts = l.slotRows;
	parts.insert(parts.end(), {l.title, l.picture, l.slotName, l.slotPlace, l.slotTimes, l.notice, l.back});
	parts.insert(parts.end(), l.portraits.begin(), l.portraits.end());
	checkOnCanvasApart(parts);
	for (const Rect& r : parts)
		CHECK(r.within(l.panel));
	m.page = MenuPage::Name;
	l = mainMenuLayout(m);
	checkOnCanvasApart({l.title, l.nameField, l.save, l.back});
}

namespace {
// A saves folder with slot 3 saved at 200, the quick save at 100 and slot 5 broken.
std::string savesWith() {
	const std::filesystem::path dir = std::filesystem::temp_directory_path() / "msr-menu-saves-test";
	std::filesystem::remove_all(dir);
	GameState g;
	SaveHead head;
	head.map = "pagirys";
	head.name = "Old one";
	head.savedAt = 200;
	REQUIRE(writeFileSafely(slotFile(dir.string(), 2), writeSave(g, head)));
	head.name.clear();
	head.savedAt = 100;
	REQUIRE(writeFileSafely(slotFile(dir.string(), QUICK_SLOT), writeSave(g, head)));
	REQUIRE(writeFileSafely(slotFile(dir.string(), 4), "broken"));
	return dir.string();
}

MainMenu inGame(const std::string& dir) {
	MainMenu m = openMenu(true, {}, SIZES);
	m.savesDir = dir;
	m.canSave = true;
	m.defaultName = "Pagirys 2026-12-20 18:30";
	return m;
}

void take(MainMenu& m, MenuItem item) {
	const std::vector<MenuEntry> entries = menuEntries(m.inGame, m.canSave);
	for (size_t i = 0; i < entries.size(); i++)
		if (entries[i].item == item)
			m.focus = static_cast<int>(i);
	menuKey(m, MenuKey::Enter);
}
} // namespace

TEST_CASE("save-load: Load lists the saves newest first, skips a broken one, asks only with unsaved progress") {
	MainMenu m = inGame(savesWith());
	take(m, MenuItem::Load);
	REQUIRE(m.page == MenuPage::Slots);
	REQUIRE(m.slots.size() == 3);
	CHECK(m.slots[0].slot == 2);
	CHECK(m.slots[1].slot == QUICK_SLOT);
	CHECK(m.slots[2].broken);
	CHECK(m.focus == 0);
	menuKey(m, MenuKey::Down);
	menuKey(m, MenuKey::Down);
	CHECK(m.focus == slotsBack(m)); // past the broken one
	const MainMenuLayout l = mainMenuLayout(m);
	CHECK(clickCentre(m, l.slotRows[2]) == MenuAction::None);
	CHECK(clickCentre(m, l.slotRows[1]) == MenuAction::Load);
	CHECK(chosenSlot(m)->slot == QUICK_SLOT);

	m.unsaved = true;
	m.focus = 0;
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None);
	CHECK(m.page == MenuPage::Confirm);
	CHECK(m.asking == MenuItem::Load);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None);
	CHECK(m.page == MenuPage::Slots);
	menuKey(m, MenuKey::Enter);
	menuKey(m, MenuKey::Left);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::Load);
	CHECK(chosenSlot(m)->slot == 2);
	menuKey(m, MenuKey::Back);
	CHECK(m.page == MenuPage::Slots);
	menuKey(m, MenuKey::Back);
	CHECK(m.page == MenuPage::Main);
	CHECK(menuEntries(true)[static_cast<size_t>(m.focus)].item == MenuItem::Load);
}

TEST_CASE("save-load: Save names the save (the default, or the slot's old name) and asks before overwriting") {
	MainMenu m = inGame(savesWith());
	take(m, MenuItem::Save);
	REQUIRE(m.page == MenuPage::Slots);
	REQUIRE(m.slots.size() == SAVE_SLOTS);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None); // slot 1, empty
	REQUIRE(m.page == MenuPage::Name);
	CHECK(m.typed == m.defaultName);
	for (int i = 0; i < 40; i++)
		eraseSaveName(m);
	typeSaveName(m, "  Before the šanc	tuary, a very long name indeed");
	CHECK(m.typed == "Before the šanctuary, a very l"); // no leading space, no tab, 30 letters
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::Save);
	CHECK(chosenSlot(m)->slot == 0);

	m.page = MenuPage::Slots;
	m.focus = 2; // slot 3: used
	menuKey(m, MenuKey::Enter);
	CHECK(m.typed == "Old one");
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None);
	CHECK(m.page == MenuPage::Confirm);
	CHECK(m.asking == MenuItem::Save);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None); // No: back to the name
	CHECK(m.page == MenuPage::Name);
	menuKey(m, MenuKey::Enter);
	CHECK(clickCentre(m, mainMenuLayout(m).yes) == MenuAction::Save);
	CHECK(chosenSlot(m)->slot == 2);

	m.page = MenuPage::Name;
	m.typed.clear();
	m.chosen = 1;
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::Save); // nothing typed: the default name
	CHECK(m.typed == m.defaultName);
	menuKey(m, MenuKey::Back);
	CHECK(m.page == MenuPage::Slots);
	CHECK(m.focus == 1);
}
