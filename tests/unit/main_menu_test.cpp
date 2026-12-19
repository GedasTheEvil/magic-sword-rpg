// The main menu (plan main-menu): its items at the title and in the game, the greyed ones skipped by the arrows and
// refused by a click, the "lose unsaved progress?" question in the game, the Options page's steps, Apply and Back,
// and the layout: every part on the canvas, apart, a click on its centre hits it.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/main_menu.h"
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
	for (const MenuEntry& e : menuEntries(true)) // greyed until plans save-load and credits
		CHECK(e.enabled == (e.item != Load && e.item != Save && e.item != Credits));
	CHECK(focused(openMenu(false, {}, SIZES)) == NewGame);
	CHECK(focused(openMenu(true, {}, SIZES)) == Resume);
}

TEST_CASE("main menu: the arrows skip the greyed items, round the ends") {
	MainMenu m = openMenu(false, {}, SIZES);
	menuKey(m, MenuKey::Down);
	CHECK(focused(m) == MenuItem::Options); // past Load and Save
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
	menuHover(m, menuAt(m, l, l.buttons[1].cx(), l.buttons[1].cy())); // Load
	CHECK(focused(m) == MenuItem::NewGame);
	CHECK(clickCentre(m, l.buttons[1]) == MenuAction::None);
	CHECK(m.page == MenuPage::Main);
}

TEST_CASE("main menu: at the title New game and Exit act at once") {
	MainMenu m = openMenu(false, {}, SIZES);
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::NewGame);
	CHECK(clickCentre(m, mainMenuLayout(m).buttons.back()) == MenuAction::Exit);
	CHECK(menuKey(m, MenuKey::Back) == MenuAction::None); // Escape at the title does not quit
}

TEST_CASE("main menu: in the game Exit and New game ask first, No the default") {
	MainMenu m = openMenu(true, {}, SIZES);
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
}
