// The Credits page (plan credits): content/credits.txt parsed (headings, rows' cells, gaps, comments), a missing file
// a line saying so, the shipped file's parts and notice, the page's scrolling and leaving.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/credits_text.h"
#include "../../src/rules/main_menu.h"
#include "../../src/world/monster_row.h"
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace {
MainMenu creditsPage(bool inGame) {
	MainMenu m = openMenu(inGame, {}, windowSizes(1920, 1080));
	const std::vector<MenuEntry> entries = menuEntries(inGame);
	m.focus = static_cast<int>(std::ranges::find(entries, MenuItem::Credits, &MenuEntry::item) - entries.begin());
	CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None);
	REQUIRE(m.page == MenuPage::Credits);
	return m;
}
} // namespace

TEST_CASE("credits: headings, rows split at |, gaps, comments") {
	std::istringstream in("// a comment\n# Music \nTrack | Author|CC0\n\n  A line of text\r\nName |\n");
	const std::vector<CreditsRow> rows = parseCredits(in);
	REQUIRE(rows.size() == 5);
	CHECK(rows[0].heading);
	CHECK(rows[0].cells == std::vector<std::string>{"Music"});
	CHECK_FALSE(rows[1].heading);
	CHECK(rows[1].cells == std::vector<std::string>{"Track", "Author", "CC0"});
	CHECK(rows[2].cells.empty());
	CHECK(rows[3].cells == std::vector<std::string>{"A line of text"});
	CHECK(rows[4].cells == std::vector<std::string>{"Name", ""});
}

TEST_CASE("credits: a missing file is a line saying so") {
	const std::vector<CreditsRow> rows = loadCredits("no/such/credits.txt");
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].cells == std::vector<std::string>{"No credits file: no/such/credits.txt"});
}

TEST_CASE("credits: the shipped file names the CC-BY author and ends with the notice") {
	const std::vector<CreditsRow> rows = loadCredits(CONTENT_DIR "credits.txt");
	auto has = [&rows](const std::string& cell) {
		return std::ranges::any_of(rows, [&](const CreditsRow& r) { return std::ranges::contains(r.cells, cell); });
	};
	CHECK(has("Inspired by Might and Magic"));
	CHECK(has("Elvaerwyn"));
	CHECK(has("Aanimaisema-tiimi"));
	REQUIRE(rows.size() > 3);
	CHECK(rows.back().cells == std::vector<std::string>{"is a coincidence."});
}

TEST_CASE("credits: Up and Down scroll between the ends") {
	MainMenu m = creditsPage(false);
	const int last = static_cast<int>(m.credits.size()) - CREDITS_SHOWN;
	REQUIRE(last > 0);
	menuKey(m, MenuKey::Up);
	CHECK(m.scroll == 0);
	menuKey(m, MenuKey::Down);
	CHECK(m.scroll == 1);
	scrollCredits(m, 1000);
	CHECK(m.scroll == last);
}

TEST_CASE("credits: Escape, Enter or a click goes back to the menu, scrolled from the top next time") {
	for (const bool inGame : {false, true}) {
		CAPTURE(inGame);
		MainMenu m = creditsPage(inGame);
		scrollCredits(m, 5);
		CHECK(menuKey(m, MenuKey::Back) == MenuAction::None);
		CHECK(m.page == MenuPage::Main);
		CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None); // Credits still focused
		CHECK(m.page == MenuPage::Credits);
		CHECK(m.scroll == 0);
		CHECK(menuKey(m, MenuKey::Enter) == MenuAction::None);
		CHECK(m.page == MenuPage::Main);
		m = creditsPage(inGame);
		CHECK(menuClick(m, menuAt(m, mainMenuLayout(m), 2.f, 2.f)) == MenuAction::None); // anywhere
		CHECK(m.page == MenuPage::Main);
	}
}
