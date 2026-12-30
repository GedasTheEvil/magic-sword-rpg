// Lesson prices (plan lesson-prices): the lowest, base and highest price of each kind by the learner's Merchant skill,
// the reputation and the region's tax; the grandmaster's; the offer and the tile alike, for the selected one; the
// table's errors; the shipped regions' taxes. The same formula without a tax: any PriceRange. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/award_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/lesson_prices.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/indoor.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

Character learner(SkillLevel merchant) {
	Character c = defaultParty(shipped().party).members[0];
	c.skills[static_cast<size_t>(Skill::Merchant)] = merchant;
	return c;
}

const SkillLevel NONE{}, NORMAL6{6, Rank::Normal}, MASTER10{10, Rank::Master}, GRANDMASTER{1, Rank::Grandmaster};

int price(LessonKind kind, SkillLevel merchant, int reputation, int tax = 0) {
	return lessonPrice(shipped().party, kind, learner(merchant), {reputation, tax});
}

} // namespace

TEST_CASE("lesson-prices: the plan's samples, a skill in Laumkiemis, Kernavė and the other towns") {
	struct Sample {
		SkillLevel merchant;
		int reputation;
		std::array<int, 3> prices; // at tax 0, 10, 20
	};
	const std::array<Sample, 8> samples = {{
		{GRANDMASTER, 0, {250, 275, 300}},
		{GRANDMASTER, -50, {250, 275, 300}}, // whatever the reputation
		{GRANDMASTER, 50, {250, 275, 300}},
		{NONE, 25, {375, 412, 450}}, // 412.5: rounded down
		{NONE, 50, {375, 412, 450}}, // the reputation counts to 25 only
		{NORMAL6, 0, {450, 495, 540}},
		{NONE, 0, {500, 550, 600}},
		{NONE, -25, {1500, 1650, 1800}},
	}};
	constexpr std::array<int, 3> TAXES = {0, 10, 20};
	for (const Sample& s : samples)
		for (size_t i = 0; i < TAXES.size(); i++) {
			CAPTURE(s.reputation);
			CAPTURE(TAXES[i]);
			CHECK(price(LessonKind::Skill, s.merchant, s.reputation, TAXES[i]) == s.prices[i]);
		}
}

TEST_CASE("lesson-prices: every kind at its lowest, base and highest") {
	const std::array<std::pair<LessonKind, PriceRange>, LESSON_KINDS> kinds = {{
		{LessonKind::Membership, {40, 60, 150}},
		{LessonKind::Knowledge, {75, 120, 250}},
		{LessonKind::Language, {175, 300, 700}},
		{LessonKind::Skill, {250, 500, 1500}},
		{LessonKind::PathSkill, {1000, 2000, 6000}},
	}};
	for (const auto& [kind, range] : kinds) {
		CAPTURE(LESSON_KIND_NAMES[static_cast<size_t>(kind)]);
		CHECK(price(kind, GRANDMASTER, -50) == range.lowest);
		CHECK(price(kind, NONE, 0) == range.base);
		CHECK(price(kind, NONE, -50) == range.highest);
	}
	CHECK(lessonKind(Skill::Light) == LessonKind::PathSkill);
	CHECK(lessonKind(Skill::Dark) == LessonKind::PathSkill);
	CHECK(lessonKind(Skill::Fire) == LessonKind::Skill);
	CHECK(lessonKind(Skill::Merchant) == LessonKind::Skill);
}

TEST_CASE("lesson-prices: a master's full haggle is the lowest from reputation 0 up, the base at Hated") {
	CHECK(price(LessonKind::Skill, MASTER10, 0) == 250);
	CHECK(price(LessonKind::Skill, MASTER10, 25) == 250); // not below it
	CHECK(price(LessonKind::Skill, MASTER10, -25) == 500);
	CHECK(price(LessonKind::Skill, MASTER10, -50) == 500);
	CHECK(price(LessonKind::Skill, GRANDMASTER, -25) == 250); // the rank, not the haggle
}

TEST_CASE("lesson-prices: rangePrice with other numbers and no tax (the fish of plan map-items)") {
	const PriceRange fish{15, 25, 30};
	CHECK(rangePrice(fish, learner(GRANDMASTER), -50) == 15);
	CHECK(rangePrice(fish, learner(NORMAL6), 15) == 20);
	CHECK(rangePrice(fish, learner(NONE), 25) == 20);
	CHECK(rangePrice(fish, learner(NONE), 0) == 25);
	CHECK(rangePrice(fish, learner(NONE), -25) == 30);
}

TEST_CASE("lesson-prices: the greeting's offer, the tile and the purse agree, for the selected one") {
	const Shipped& s = shipped();
	Party p = defaultParty(s.party);
	p.gold = 1000;
	p.members[1].skills[static_cast<size_t>(Skill::Merchant)] = GRANDMASTER;
	p.standing["duke"].points = -30;
	Talker milena{s.tables.npc("milena"), &s.talk.at("milena"), nullptr, nullptr, "duke"};
	milena.tax = 10;
	const auto check = [&](int selected, const std::string& tongue, const std::string& guild) {
		const std::string said = talkGreeting(milena, p, s.party, 0, selected);
		CHECK(said.contains("I can teach you the Slavic tongue for " + tongue + " gold."));
		CHECK(said.contains("I can make you a member of the Guild of Mind for " + guild + " gold."));
		const auto tiles = talkOptions(milena, p, s.tables, s.party, selected);
		CHECK(std::ranges::contains(tiles, "Join the Guild of Mind for " + guild, &TalkOption::title));
		const auto lessons = talkOptions(milena, p, s.tables, s.party, selected, TalkMenu::Learn);
		const auto slavic = std::ranges::find(lessons, "slavic", &TalkOption::id);
		REQUIRE(slavic != lessons.end());
		CHECK(slavic->title == "Learn Slavic for " + tongue);
		return *slavic;
	};
	check(0, "770", "165");
	const TalkOption cheap = check(1, "192", "44"); // 192.5
	const TalkAct done = act(cheap, milena, p, s.tables, s.party, 1, [](const ItemRow&) { return ItemCells{}; });
	CHECK(done.message == p.members[1].name + " learns the Slavic tongue for 192 gold");
	CHECK(p.gold == 1000 - 192);
}

TEST_CASE("lesson-prices: the table's errors: a missing or doubled kind, numbers out of order or below 1") {
	const std::string head = "kind\tlowest\tbase\thighest\n";
	const std::string rest = "knowledge\t1\t2\t3\nlanguage\t2\t2\t2\nskill\t1\t2\t3\npath_skill\t1\t2\t3\n";
	const auto errorsOf = [&](const std::string& rows) {
		MapErrors errors("l.tsv");
		static_cast<void>(parseLessonPrices(head + rows, errors));
		return errors.all();
	};
	CHECK(errorsOf("membership\t1\t2\t3\n" + rest).empty());
	CHECK(errorsOf(rest) == std::vector<std::string>{"l.tsv: no row for the lesson 'membership'"});
	for (const char* bad :
		 {"0\t2\t3", "-1\t2\t3", "3\t2\t4", "1\t4\t3", "1\t\t3", "1\t2\tx", "1\t2\t3\nmembership\t1\t2\t3"}) {
		CAPTURE(bad);
		CHECK(errorsOf(std::string("membership\t") + bad + "\n" + rest).size() == 1);
	}
	CHECK_FALSE(errorsOf("membership\t1\t2\t3\nrank\t1\t2\t3\n" + rest).empty());
}

TEST_CASE("lesson-prices: the shipped regions' taxes") {
	const std::string maps = CONTENT_DIR "maps";
	const std::array<std::pair<const char*, int>, 6> taxes = {{
		{"pagirys", 0},
		{"kernave", 10},
		{"medvegalis", 20},
		{"ritterburg", 20},
		{"belozersk", 20},
		{"vilkakalnis", 20},
	}};
	for (const auto& [name, tax] : taxes) {
		CAPTURE(name);
		std::ifstream in(Paths::findDir(maps, name) + "/region.map");
		std::stringstream text;
		text << in.rdbuf();
		const MapHeader header = readMapHeader(text.str(), "region");
		CHECK(header.tax.line > 0);
		CHECK(taxOf(header) == tax);
	}
}

TEST_CASE("lesson-prices: a party without a Balt finds Anselm's 300 in the bat cave and the bog, on the average") {
	const Shipped& s = shipped();
	std::vector<std::string> errors;
	const std::optional<IndoorMap> cave = loadIndoor(Paths::findDir(CONTENT_DIR "maps", "bat-cave"), s.tables, errors);
	const std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), s.tables, errors);
	REQUIRE(cave);
	REQUIRE(land);
	const auto average = [](const Dice& d) { return static_cast<float>(d.count * (d.sides + 1)) / 2.f + d.bonus; };
	float gold = START_GOLD;
	for (const PlacedMonster& m : cave->monsters)
		gold += static_cast<float>(m.count) * average(s.tables.monster(m.id)->gold);
	for (const PlacedChest& c : cave->chests)
		gold += average(parseDice(c.gold).value_or(Dice{}));
	for (const PlacedMonster& m : land->text.monsters)
		if (s.tables.monster(m.id)->family == "drowned")
			gold += static_cast<float>(m.count) * average(s.tables.monster(m.id)->gold);
	CAPTURE(gold);
	CHECK(gold >= static_cast<float>(price(LessonKind::Language, NONE, 0)));
}
