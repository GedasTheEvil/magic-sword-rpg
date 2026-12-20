// The main menu (plan main-menu): its items at the title and in the game, the greyed ones skipped by the arrows and
// refused by a click, the "lose unsaved progress?" question in the game (plan save-load: only with unsaved progress),
// the Options page's steps, Apply and Back, the Load and Save pages (plan save-load: the slots, the name, overwrite
// asked), and the layout: every part on the canvas, apart, a click on its centre hits it.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/main_menu.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/save_slots.h"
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
	for (const MenuEntry& e : menuEntries(true)) // greyed until plan credits
		CHECK(e.enabled == (e.item != Credits));
	for (const MenuEntry& e : menuEntries(false)) // nothing to save at the title
		CHECK(e.enabled == (e.item != Save && e.item != Credits));
	for (const MenuEntry& e : menuEntries(true, false)) // the party down
		CHECK(e.enabled == (e.item != Save && e.item != Credits));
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
	CHECK(focused(m) == MenuItem::Exit); // past Credits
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
	menuKey(m, MenuKey::Left); // the sound volume
	CHECK(m.settings.sound.effects == 100 - VOLUME_STEP);
	menuKey(m, MenuKey::Right);
	menuKey(m, MenuKey::Right);
	CHECK(m.settings.sound.effects == 100); // the end kept
	m.focus = static_cast<int>(OptionRow::Brightness);
	menuKey(m, MenuKey::Right);
	CHECK(optionValue(m.settings, OptionRow::Brightness) == "105%");
	m.focus = static_cast<int>(OptionRow::InvertMouse);
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings.mouse.invertY);
	m.focus = static_cast<int>(OptionRow::AlwaysRun); // plan always-run
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings.controls.alwaysRun);
	CHECK(optionValue(m.settings, OptionRow::AlwaysRun) == "On");
	const MainMenuLayout l = mainMenuLayout(m);
	CHECK(clickCentre(m, l.rows[static_cast<size_t>(OptionRow::Resolution)].raise) == MenuAction::None);
	CHECK(m.settings.display.width == 1366);
	CHECK(clickCentre(m, l.apply) == MenuAction::Apply);
	CHECK(m.page == MenuPage::Options);
	CHECK(m.applied.display.width == 1366);
	CHECK(m.applied.mouse.invertY);
	menuKey(m, MenuKey::Up); // from Apply to the last row
	CHECK(m.focus == OPTION_ROWS - 1);
	menuKey(m, MenuKey::Left);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None);
	CHECK(focused(m) == MenuItem::Options);
	CHECK(m.applied.display.brightness == 105); // the step after Apply dropped
	menuKey(m, MenuKey::Enter);
	CHECK(m.settings == m.applied);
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
	MainMenuLayout l = mainMenuLayout(m);
	std::vector<Rect> parts = {l.title, l.apply, l.back};
	for (const OptionRowRects& r : l.rows)
		parts.insert(parts.end(), {r.label, r.lower, r.value, r.raise});
	checkOnCanvasApart(parts);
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
