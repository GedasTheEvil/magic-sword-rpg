// The third tier's perks (plan tier3-perks): a class's skill bonus in the level every effect reads, not in the
// trainers' checks nor on a skill not known; the Paladin's mana and self schools, the Leitis's health, counted back
// over all the levels at the change of class. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/skill_info.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/rank_trainers.h"
#include "../../src/rules/class_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

const Tables& T() { return shipped().tables; }
const PartyTables& P() { return shipped().party; }

void know(Character& c, Skill s, int level, Rank rank) { c.skills[static_cast<size_t>(s)] = {level, rank}; }

// The default party with Darius a level 10 Champion, at full health.
Party champion() {
	Party p = defaultParty(P());
	Character& c = p.members[0];
	c.level = 10;
	changeClass(P(), c, *P().classRow("fighter_champion"));
	c.health = c.healthMax;
	return p;
}

} // namespace

TEST_CASE("tier3-perks: a class bonus raises a known skill's level, not its base, nothing on one not known") {
	Party p = champion();
	Character& c = p.members[0];
	know(c, Skill::Spear, 4, Rank::Normal);
	know(c, Skill::Shield, 0, Rank::Normal);
	CHECK(c.skill(Skill::Spear).level == 4); // a Champion has none
	c.doll[static_cast<size_t>(Slot::MainHand)] = foundItem(T(), "spear");
	const int attack = meleeAttack(T(), P(), c).skill;

	changeClass(P(), c, *P().classRow("fighter_dark"));
	CHECK(c.skill(Skill::Spear).level == 9);
	CHECK(c.baseSkill(Skill::Spear).level == 4);
	CHECK(c.skill(Skill::Shield).level == 0);
	CHECK(meleeAttack(T(), P(), c).skill == attack + 5);
	CHECK(skillLevelText(c, Skill::Spear) == "4 +5");
	CHECK(skillLevelText(c, Skill::Sword) == std::to_string(c.baseSkill(Skill::Sword).level));
	CHECK(skillInfoBox(P(), c, Skill::Spear, Path::None).bonus == "Bonus: +5");

	// The next level costs what the base's does, and raises the base.
	c.skillPoints = 5;
	CHECK(clickSkill(c, Skill::Spear).empty());
	CHECK(c.skillPoints == 0);
	CHECK(c.baseSkill(Skill::Spear).level == 5);
	CHECK(c.skill(Skill::Spear).level == 10);
}

TEST_CASE("tier3-perks: a trainer asks the level without the bonus") {
	Party p = champion();
	Character& c = p.members[0];
	changeClass(P(), c, *P().classRow("fighter_dark"));
	p.gold = 100'000;
	const int needed = P().rankLevel[static_cast<size_t>(Rank::Expert)];
	RankTeaching lesson;
	lesson.skill = Skill::Spear;
	lesson.rank = Rank::Expert;
	know(c, Skill::Spear, needed - 1, Rank::Normal);
	CHECK(c.skill(Skill::Spear).level > needed);
	CHECK(canLearnRank(P(), p, 0, lesson, nullptr) == RankLearnCheck::Level);
	know(c, Skill::Spear, needed, Rank::Normal);
	CHECK(canLearnRank(P(), p, 0, lesson, nullptr) == RankLearnCheck::Ok);
}

TEST_CASE("tier3-perks: the Paladin's mana over all his levels at once, the self schools and Light to expert") {
	Party p = champion();
	Character& c = p.members[0];
	CHECK(c.manaMax == 0);
	const ClassRow& row = *P().classRow("fighter_light");
	const int hurt = 7;
	c.health -= hurt;
	changeClass(P(), c, row);
	CHECK(c.classId == "fighter_light");
	CHECK(c.manaMax == maxMana(P(), row, 10, c.attribute(Attribute::Intellect), c.attribute(Attribute::Personality)));
	CHECK(c.manaMax >= row.mana + 10);
	CHECK(c.mana == c.manaMax);
	CHECK(c.health == c.healthMax - hurt); // the wounds stay
	for (const Skill s : {Skill::Spirit, Skill::Mind, Skill::Body, Skill::Light})
		CHECK(row.maxRank[static_cast<size_t>(s)] == Rank::Expert);
	CHECK_FALSE(P().classRow("fighter_dark")->maxRank[static_cast<size_t>(Skill::Spirit)]);
	know(c, Skill::HeavyArmour, 2, Rank::Normal);
	CHECK(c.skill(Skill::HeavyArmour).level == 7);
}

TEST_CASE("tier3-perks: the Leitis has more health than the Paladin and no mana; his resistances are his class's") {
	Party light = champion(), dark = champion();
	const std::array<int, RESISTANCES> before = dark.members[0].resist;
	changeClass(P(), light.members[0], *P().classRow("fighter_light"));
	const ClassRow& row = *P().classRow("fighter_dark");
	changeClass(P(), dark.members[0], row);
	CHECK(dark.members[0].healthMax > light.members[0].healthMax);
	CHECK(dark.members[0].health == dark.members[0].healthMax);
	CHECK(dark.members[0].manaMax == 0);
	for (size_t r = 0; r < before.size(); r++)
		CHECK(dark.members[0].resist[r] - before[r] == row.resist[r] - P().classRow("fighter_champion")->resist[r]);
}

TEST_CASE("tier3-perks: a skill_bonus cell that is no SKILL+N is an error") {
	std::string head, cells;
	const auto cell = [&](const std::string& column, const std::string& value) {
		head += (head.empty() ? "" : "\t") + column;
		cells += (cells.empty() ? "" : "\t") + value;
	};
	const auto errorsOf = [&](const std::string& bonus) {
		MapErrors errors("c");
		(void)parseClasses(head + "\tskill_bonus\n" + cells + "\t" + bonus + "\n", errors);
		int found = 0;
		for (const std::string& e : errors.all())
			found += e.find("skill_bonus") != std::string::npos ? 1 : 0;
		return found;
	};
	cell("id", "a");
	cell("name", "A");
	cell("tier", "1");
	CHECK(errorsOf("spear+5 shield+2") == 0);
	CHECK(errorsOf("spear") == 1);
	CHECK(errorsOf("spear+0") == 1);
	CHECK(errorsOf("spear+x sword+1") == 1);
	CHECK(errorsOf("lute+5") == 1);
}
