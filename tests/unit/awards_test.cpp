// Awards (plan awards-page): granted once, a knowledge the party's, the page's groups and order, its rows, hit tests
// and scrolling. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/ui_layout.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <string>
#include <utility>
#include <vector>

using ui::Rect;

namespace {

const PartyTables& shipped() {
	static const PartyTables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> loaded = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

std::vector<std::string> idsOf(const std::vector<const AwardRow*>& rows) {
	std::vector<std::string> ids;
	for (const AwardRow* r : rows)
		ids.push_back(r->id);
	return ids;
}

// The default party without its knowledge from birth (plan knowledge-per-person).
Party bareParty(const PartyTables& t) {
	Party party = defaultParty(t);
	for (Character& c : party.members)
		c.awards.clear();
	return party;
}

} // namespace

TEST_CASE("awards: granted once, each the character's own, a knowledge too (plan knowledge-per-person)") {
	const PartyTables& t = shipped();
	Party party = bareParty(t);
	CHECK(grant(t, party, 0, "quest_bat_cave"));
	CHECK_FALSE(grant(t, party, 0, "quest_bat_cave")); // a second grant is nothing
	CHECK(party.members[0].awards == std::vector<std::string>{"quest_bat_cave"});
	CHECK(has(t, party, 0, "quest_bat_cave"));
	CHECK_FALSE(has(t, party, 1, "quest_bat_cave")); // its own
	CHECK(grant(t, party, 2, "cartography"));
	CHECK(has(t, party, 2, "cartography"));
	CHECK_FALSE(has(t, party, 3, "cartography")); // its own
	CHECK_FALSE(grant(t, party, 2, "cartography"));
	CHECK(grant(t, party, 3, "cartography"));
	CHECK(party.members[2].awards == std::vector<std::string>{"cartography"});
	CHECK_FALSE(grant(t, party, 0, "no_such_award"));
	CHECK_FALSE(grant(t, party, 4, "quest_herb_woman"));
}

TEST_CASE("awards: the page's order: knowledge, guilds, promotions, quests, each as earned") {
	const PartyTables& t = shipped();
	Party party = bareParty(t);
	grant(t, party, 0, "quest_herb_woman");
	grant(t, party, 0, "promotion_fighter_champion");
	grant(t, party, 0, "rune_lore");
	grant(t, party, 0, "quest_bat_cave");
	grant(t, party, 0, "guild_air"); // plan magic-guilds
	grant(t, party, 0, "baltic");
	grant(t, party, 1, "baltic");
	CHECK(
		idsOf(awardsOf(t, party, 0)) == std::vector<std::string>{
											"rune_lore",
											"baltic",
											"guild_air",
											"promotion_fighter_champion",
											"quest_herb_woman",
											"quest_bat_cave"
										}
	);
	CHECK(idsOf(awardsOf(t, party, 1)) == std::vector<std::string>{"baltic"});
	// The promotion names the class for the character's sex.
	Character c = party.members[0];
	const AwardRow& healer = *t.award("promotion_herbalist_alchemist");
	CHECK(awardText(t, c, healer) == "Promoted to Alchemist");
	CHECK(awardText(t, c, healer, true) == "Made Alchemist for the work of every colour and every rank.");
	c.classId = "missionary_dark";
	const AwardRow named = {"x", AwardKind::Promotion, "Now {class}", "", "missionary_dark", 0};
	c.sex = Sex::Female;
	CHECK(awardText(t, c, named) == "Now Vaidilutė");
	c.sex = Sex::Male;
	CHECK(awardText(t, c, named) == "Now Vaidila");
}

TEST_CASE("awards: a promotion row names its class; an unknown kind is an error") {
	MapErrors errors("awards.tsv");
	const std::string head = "id\tkind\ttext\tinfo\tclass\n";
	const std::vector<AwardRow> rows = parseAwards(
		head + "q\tquest\tQ\t\t\np\tpromotion\tP {class}\tlonger\tfighter_champion\n",
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].info == "Q"); // the row's text by default
	CHECK(rows[1].classId == "fighter_champion");
	MapErrors bad("awards.tsv");
	parseAwards(head + "p\tpromotion\tP\t\t\nx\tfeat\tX\t\t\n", bad);
	CHECK(bad.all().size() == 2);
}

TEST_CASE("the Awards page: a heading per kind, the rows under it, hit tests; empty says so; long lists scroll") {
	const PartyTables& t = shipped();
	Party party = bareParty(t);
	const CharacterScreenLayout l = characterScreen(CharacterPage::Awards);
	CHECK(pageButton(CharacterPage::Awards) == ScreenButton::Awards);
	CHECK(buttonPage(ScreenButton::Awards) == CharacterPage::Awards);
	CHECK(buttonPage(ScreenButton::Exit) == std::nullopt);
	const Rect& awardsButton = l.buttons[static_cast<size_t>(ScreenButton::Awards)];
	CHECK(buttonAt(l, awardsButton.cx(), awardsButton.cy()) == ScreenButton::Awards);

	AwardsPageLayout p = awardsPage(l, t, party, 0);
	CHECK(p.empty);
	CHECK(p.lines.empty());
	grant(t, party, 0, "quest_bat_cave");
	grant(t, party, 0, "baltic");
	grant(t, party, 0, "promotion_fighter_champion");
	p = awardsPage(l, t, party, 0);
	CHECK_FALSE(p.empty);
	REQUIRE(p.lines.size() == 4); // the quest is in the notes (plan party-notes)
	CHECK(p.lines[0].award == nullptr);
	CHECK(p.lines[0].kind == AwardKind::Knowledge);
	CHECK(p.lines[1].award->id == "baltic");
	CHECK(p.lines[2].kind == AwardKind::Promotion);
	CHECK(p.lines[3].award->id == "promotion_fighter_champion");
	CHECK(p.maxScroll == 0);
	CHECK(p.header.within(l.page));
	CHECK(p.panel.within(l.page));
	CHECK_FALSE(p.header.overlaps(p.panel));
	for (size_t i = 0; i < p.lines.size(); i++) {
		CAPTURE(i);
		const AwardLine& line = p.lines[i];
		CHECK(line.rect.within(p.panel));
		CHECK(awardAt(p, line.rect.cx(), line.rect.cy()) == line.award); // a heading: none
		if (i > 0)
			CHECK(line.rect.y + line.rect.h <= p.lines[i - 1].rect.y + 0.001f);
	}
	CHECK(awardAt(p, p.header.cx(), p.header.cy()) == nullptr);
	// On the full screen at 4:3, 16:9, 21:9 (plan full-screen-screens): the canvas is one for every window.
	for (const auto& [w, h] : {std::pair{1024, 768}, {1280, 720}, {2560, 1080}})
		CHECK(p.panel.within(ui::screenArea(w, h)));

	// More awards than lines (20 more promotions): scrolled, clamped, the rest shown from the scroll on.
	PartyTables many = t;
	for (int i = 0; i < 20; i++)
		many.awards.push_back(
			{"rise_" + std::to_string(i), AwardKind::Promotion, "Rise " + std::to_string(i), "", "", 0}
		);
	for (const AwardRow& row : many.awards)
		grant(many, party, 0, row.id);
	const PartyTables& t2 = many;
	const AwardsPageLayout top = awardsPage(l, t2, party, 0);
	const auto rows = std::ranges::count_if(many.awards, [](const AwardRow& r) { return r.kind != AwardKind::Quest; });
	const int total = static_cast<int>(rows) + static_cast<int>(AWARD_KIND_TITLES.size()); // a heading per kind
	CHECK(top.maxScroll == total - static_cast<int>(top.lines.size()));
	REQUIRE(top.maxScroll > 0);
	const AwardsPageLayout down = awardsPage(l, t2, party, 0, 2);
	CHECK(down.scroll == 2);
	CHECK(down.lines.front().award == top.lines[2].award);
	CHECK(down.lines.front().rect == top.lines.front().rect);
	CHECK(awardsPage(l, t2, party, 0, 999).scroll == top.maxScroll);
	CHECK(awardsPage(l, t2, party, 0, -5).scroll == 0);
	for (const AwardLine& line : awardsPage(l, t2, party, 0, top.maxScroll).lines)
		CHECK(line.rect.within(top.panel));
}
