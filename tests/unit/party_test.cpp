// The party's tables and rules (plan party-stats): classes and promotions, skills and ranks, conditions, the
// attribute bonus, health and mana, the creation rule, equipping, the inventory grid, the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/inventory.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <string>
#include <vector>
#include <array>

namespace {

bool anyHas(const std::vector<std::string>& list, const std::string& part) {
	return std::ranges::any_of(list, [&](const std::string& s) { return s.find(part) != std::string::npos; });
}

const std::string CLASS_HEAD =
	"id\tname\ttier\tfrom\tpath\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\t"
	"bonus_points\thealth\thealth_gain\tmana\tmana_gain\tcasting\tresist_fire\tskills_fixed\t"
	"skills_pick\thomeland\n";
const std::string WARRIOR =
	"warrior\tWarrior\t1\t\t\t16 9-30\t7 5-15\t7 5-15\t15 9-30\t13 7-25\t12 7-25\t20\t30\t4\t\t\t"
	"none\t\tsword light_armour\taxe shield bodybuilding\tany\n";
const std::string WITCH =
	"witch\tSorcerer\t1\t\t\t7 5-15\t16 9-30\t9 5-20\t9 5-20\t10 5-20\t13 7-25\t20\t14\t2\t14\t4\t"
	"intellect\t10\tdagger fire\tstaff air water\tbaltic\n";

std::vector<std::string> classErrors(const std::string& rows) {
	MapErrors errors("c.tsv");
	parseClasses(CLASS_HEAD + rows, errors);
	return errors.all();
}

// MM's table, cut short: 13 is 0, 15 +1, 17 +2, 25 +5.
std::vector<BonusStep> bonusSteps() { return {{0, -6}, {11, -1}, {13, 0}, {15, 1}, {17, 2}, {21, 4}, {25, 5}}; }

// A warrior and a witch with their promotions, the shipped ranks.
PartyTables smallTables() {
	PartyTables t;
	MapErrors errors("c.tsv");
	t.classes = parseClasses(
		CLASS_HEAD + WARRIOR + WITCH + "warrior_veteran\tVeteran\t2\twarrior\t\t\t\t\t\t\t\t\t\t5\t\t\t\t\t\t\n",
		errors
	);
	REQUIRE(errors.empty());
	for (ClassRow& c : t.classes) {
		for (Skill s : {Skill::Sword, Skill::LightArmour, Skill::Axe, Skill::Shield, Skill::Bodybuilding})
			if (c.id.starts_with("warrior"))
				c.maxRank[static_cast<size_t>(s)] = c.tier == 1 ? Rank::Expert : Rank::Master;
		for (Skill s : {Skill::Dagger, Skill::Fire, Skill::Staff, Skill::Air, Skill::Water})
			if (c.id == "witch")
				c.maxRank[static_cast<size_t>(s)] = Rank::Grandmaster;
	}
	t.rankLevel = {1, 4, 7, 10};
	t.bonusSteps = bonusSteps();
	for (int i = 0; i < CONDITIONS; i++)
		t.conditions.push_back({static_cast<Condition>(i), CONDITION_NAMES[static_cast<size_t>(i)], i * 10});
	return t;
}

CreationChoice warriorChoice() {
	return {"Darius", 0, Sex::Male, "warrior", {25, 7, 7, 22, 17, 12}, {Skill::Shield, Skill::Bodybuilding}};
}

} // namespace

TEST_CASE("classes: a promotion takes its class's empty cells, a tier 1 row its creation") {
	MapErrors errors("c.tsv");
	const std::vector<ClassRow> rows = parseClasses(
		CLASS_HEAD + WITCH +
			"witch_storm\tStorm Sorcerer\t2\twitch\t\t\t\t\t\t\t\t\t\t\t\t5\t\t\t\t\n"
			"witch_light\tWhite Sorcerer\t3\twitch_storm\tlight\t\t\t\t\t\t\t\t\t\t\t6\t\t\t\t\n",
		errors
	);
	CHECK(errors.all() == std::vector<std::string>{});
	REQUIRE(rows.size() == 3);
	CHECK(rows[0].attributes[static_cast<size_t>(Attribute::Intellect)].base == 16);
	CHECK(rows[0].attributes[static_cast<size_t>(Attribute::Intellect)].max == 30);
	CHECK(rows[0].fixedSkills == std::vector<Skill>{Skill::Dagger, Skill::Fire});
	CHECK(rows[0].homeland == Homeland::Baltic); // plan class-homelands
	CHECK(rows[1].health == 14);
	CHECK(rows[1].manaGain == 5);
	CHECK(rows[1].casting == Casting::Intellect);
	CHECK(rows[1].resist[static_cast<size_t>(Resistance::Fire)] == 10);
	CHECK(rows[2].manaGain == 6);
	CHECK(rows[2].path == Path::Light);
}

TEST_CASE("classes: a promotion's class above it, a tier below; the path at tier 3 alone") {
	CHECK(anyHas(
		classErrors(WARRIOR + "warrior_x\tX\t2\tknight\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"),
		"'knight' is no class row above"
	));
	CHECK(anyHas(
		classErrors(WARRIOR + "warrior_x\tX\t3\twarrior\tdark\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"),
		"is tier 1, not 2"
	));
	CHECK(
		anyHas(classErrors(WARRIOR + "warrior_x\tX\t2\twarrior\tdark\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"), "path: tier 3")
	);
	CHECK(anyHas(
		classErrors("x\tX\t1\t\t\t9\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t\t1\t1\t\t\tnone\t\ta b\tc d\tbaltic\n"),
		"might: '9' is not BASE MIN-MAX"
	));
	CHECK(anyHas(
		classErrors(WARRIOR + "warrior_x\tX\t2\twarrior\t\t20 9-30\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"),
		"only tier 1 has attributes"
	));
	CHECK(anyHas(
		classErrors(
			"x\tX\t1\t\t\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t\t1\t1\t\t\tnone\t\tsword\taxe bow\tbaltic\n"
		),
		"skills_fixed: needs 2"
	));
	// plan class-homelands: tier 1 names one, a promotion none.
	CHECK(anyHas(
		classErrors("x\tX\t1\t\t\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t\t1\t1\t\t\tnone\t\ta b\tc d\t\n"),
		"homeland: tier 1 needs it"
	));
	CHECK(anyHas(
		classErrors(
			"x\tX\t1\t\t\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t7 5-15\t\t1\t1\t\t\tnone\t\ta b\tc d\tgaul\n"
		),
		"'gaul' is not one of"
	));
	CHECK(anyHas(
		classErrors(WARRIOR + "warrior_x\tX\t2\twarrior\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\tany\n"),
		"homeland: only tier 1 has it"
	));
}

TEST_CASE("skills: a row per skill, a class's highest rank by column") {
	const std::string HEAD =
		"id\tname\tgroup\ttext\trank_normal\trank_expert\trank_master\trank_grandmaster\twarrior\n";
	MapErrors classErrors("c.tsv");
	std::vector<ClassRow> classes = parseClasses(CLASS_HEAD + WARRIOR, classErrors);
	MapErrors errors("s.tsv");
	const std::vector<SkillRow> rows = parseSkills(
		HEAD + "sword\tSword\tweapon\tSwords.\tN\tE\tM\tG\texpert\nfire\tFire magic\tmagic\tFire.\tN\tE\tM\tG\t\n",
		classes,
		errors
	);
	CHECK(rows[static_cast<size_t>(Skill::Sword)].name == "Sword");
	CHECK(rows[static_cast<size_t>(Skill::Sword)].text == "Swords.");
	CHECK(rows[static_cast<size_t>(Skill::Sword)].rankText[2] == "M");
	CHECK(classes[0].maxRank[static_cast<size_t>(Skill::Sword)] == Rank::Expert);
	CHECK_FALSE(classes[0].maxRank[static_cast<size_t>(Skill::Fire)].has_value());
	CHECK(anyHas(errors.all(), "s.tsv: no row for the skill 'dagger'"));
	MapErrors bad("s.tsv");
	parseSkills(HEAD + "swrd\tSword\tweapon\tSwords.\tN\tE\tM\tG\texpert\n", classes, bad);
	CHECK(anyHas(bad.all(), "s.tsv:2: id: 'swrd' is not a skill"));
	// What a skill is and does at each rank is required (plan skill-info-box): the info box shows it.
	MapErrors noText("s.tsv");
	parseSkills(HEAD + "sword\tSword\tweapon\t\tN\tE\t\tG\texpert\n", classes, noText);
	CHECK(anyHas(noText.all(), "s.tsv:2: text"));
	CHECK(anyHas(noText.all(), "s.tsv:2: rank_master"));
}

TEST_CASE("skill points (plan character-skills-page): level N to N+1 costs N+1; a known skill only") {
	CHECK(skillRaiseCost(1) == 2);
	CHECK(skillRaiseCost(4) == 5);
	Character c;
	c.skills[static_cast<size_t>(Skill::Sword)] = {.level = 2, .rank = Rank::Normal};
	c.skillPoints = 5;
	CHECK(canRaiseSkill(c, Skill::Axe) == RaiseCheck::NotKnown);
	CHECK(raiseSkill(c, Skill::Axe) == RaiseCheck::NotKnown);
	CHECK(c.skillPoints == 5);
	CHECK(raiseSkill(c, Skill::Sword) == RaiseCheck::Ok); // 2 -> 3 costs 3
	CHECK(c.skill(Skill::Sword).level == 3);
	CHECK(c.skillPoints == 2);
	CHECK(canRaiseSkill(c, Skill::Sword) == RaiseCheck::Points); // 3 -> 4 costs 4
	CHECK(raiseSkill(c, Skill::Sword) == RaiseCheck::Points);
	CHECK(c.skill(Skill::Sword).level == 3);
	CHECK(c.skillPoints == 2);
	// No level cap: the rank caps only what a trainer teaches.
	c.skills[static_cast<size_t>(Skill::Sword)] = {.level = 30, .rank = Rank::Normal};
	c.skillPoints = 31;
	CHECK(raiseSkill(c, Skill::Sword) == RaiseCheck::Ok);
	CHECK(c.skill(Skill::Sword).level == 31);
	CHECK(c.skillPoints == 0);
}

TEST_CASE("the attribute bonus follows the steps") {
	const PartyTables t = smallTables();
	CHECK(attributeBonus(t, 0) == -6);
	CHECK(attributeBonus(t, 12) == -1);
	CHECK(attributeBonus(t, 13) == 0);
	CHECK(attributeBonus(t, 16) == 1);
	CHECK(attributeBonus(t, 24) == 4);
	CHECK(attributeBonus(t, 400) == 5);
}

TEST_CASE("health and mana from class, level and attributes") {
	const PartyTables t = smallTables();
	const ClassRow& warrior = *t.classRow("warrior");
	const ClassRow& witch = *t.classRow("witch");
	CHECK(maxHealth(t, warrior, 1, 13) == 34); // 30 + 1 x (4 + 0)
	CHECK(maxHealth(t, warrior, 3, 25) == 57); // 30 + 3 x (4 + 5)
	CHECK(maxHealth(t, witch, 2, 0) == 16); // 14 + 2 x at least 1
	CHECK(maxMana(t, warrior, 5, 30, 30) == 0); // casts nothing
	CHECK(maxMana(t, witch, 1, 25, 0) == 23); // 14 + (4 + 5)
	ClassRow both = witch;
	both.casting = Casting::Both;
	CHECK(maxMana(t, both, 1, 25, 17) == 14 + 4 + 3); // the bonuses' mean, (5 + 2) / 2
	CHECK(t.classRow("warrior_veteran")->health == 30); // a promotion keeps the base,
	CHECK(maxHealth(t, *t.classRow("warrior_veteran"), 1, 13) == 35); // its own gain
}

TEST_CASE("conditions: the worst shows; unconscious at 0, dead at minus endurance") {
	const PartyTables t = smallTables();
	Character c = createCharacter(t, warriorChoice());
	CHECK(worstCondition(t, c.conditions) == Condition::Good);
	c.conditions.set(static_cast<size_t>(Condition::Poisoned));
	c.conditions.set(static_cast<size_t>(Condition::Weak));
	CHECK(worstCondition(t, c.conditions) == Condition::Poisoned);
	c.health = 0;
	updateHealthConditions(c);
	CHECK(worstCondition(t, c.conditions) == Condition::Unconscious);
	c.health = 5;
	updateHealthConditions(c);
	CHECK(worstCondition(t, c.conditions) == Condition::Poisoned);
	c.health = -21; // endurance 22
	updateHealthConditions(c);
	CHECK(worstCondition(t, c.conditions) == Condition::Unconscious);
	c.health = -22;
	updateHealthConditions(c);
	CHECK(worstCondition(t, c.conditions) == Condition::Dead);
	CHECK_FALSE(c.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	c.health = 10;
	updateHealthConditions(c);
	CHECK(worstCondition(t, c.conditions) == Condition::Dead);
}

TEST_CASE("selection (plan party-ui): only one who can act; the next able one once it cannot") {
	const PartyTables t = smallTables();
	Party party;
	for (Character& c : party.members)
		c = createCharacter(t, warriorChoice());
	auto knockOut = [&](int i, Condition c) {
		party.members[static_cast<size_t>(i)].conditions.set(static_cast<size_t>(c));
	};
	CHECK(selectMember(t, party, 0, 2) == 2);
	CHECK(selectMember(t, party, 0, 7) == 0); // no such key
	knockOut(2, Condition::Poisoned);
	CHECK(canAct(t, party.members[2]));
	CHECK(selectMember(t, party, 0, 2) == 2);
	knockOut(2, Condition::Unconscious);
	CHECK_FALSE(canAct(t, party.members[2]));
	CHECK(selectMember(t, party, 0, 2) == 0);
	CHECK(keepSelection(t, party, 1) == 1);
	CHECK(keepSelection(t, party, 2) == 3); // the next one
	knockOut(3, Condition::Dead);
	knockOut(0, Condition::Stoned);
	CHECK(keepSelection(t, party, 2) == 1); // past the end, round to the start
	knockOut(1, Condition::Paralysed); // paralysed is below unconscious: still able
	CHECK(keepSelection(t, party, 2) == 1);
	knockOut(1, Condition::Unconscious);
	CHECK(keepSelection(t, party, 2) == -1);
	CHECK(keepSelection(t, party, -1) == -1);
	for (Character& c : party.members)
		c.conditions.reset();
	CHECK(keepSelection(t, party, -1) == 0); // woken after all were down: the first one
}

TEST_CASE("a skill's rank rises within the class's maximum, at the next rank's level") {
	const PartyTables t = smallTables();
	const ClassRow& warrior = *t.classRow("warrior");
	const ClassRow& veteran = *t.classRow("warrior_veteran");
	CHECK(canRaiseRank(t, warrior, Skill::Sword, {0, Rank::Normal}) == RankCheck::NotKnown);
	CHECK(canRaiseRank(t, warrior, Skill::Sword, {3, Rank::Normal}) == RankCheck::LevelTooLow);
	CHECK(canRaiseRank(t, warrior, Skill::Sword, {4, Rank::Normal}) == RankCheck::Ok);
	CHECK(canRaiseRank(t, warrior, Skill::Sword, {9, Rank::Expert}) == RankCheck::ClassMax);
	CHECK(canRaiseRank(t, veteran, Skill::Sword, {6, Rank::Expert}) == RankCheck::LevelTooLow);
	CHECK(canRaiseRank(t, veteran, Skill::Sword, {7, Rank::Expert}) == RankCheck::Ok);
	CHECK(canRaiseRank(t, warrior, Skill::Fire, {9, Rank::Normal}) == RankCheck::ClassMax);
	CHECK(canRaiseRank(t, warrior, Skill::Sword, {20, Rank::Grandmaster}) == RankCheck::Top);
}

TEST_CASE("creation: the points within the pool and the ranges, two picks from the list") {
	const PartyTables t = smallTables();
	const ClassRow& warrior = *t.classRow("warrior");
	CreationChoice c = warriorChoice();
	CHECK(pointsLeft(warrior, c.attributes) == 0);
	CHECK(creationErrors(t, c).empty());
	c.attributes[0] = 30;
	CHECK(pointsLeft(warrior, c.attributes) == -5);
	CHECK(anyHas(creationErrors(t, c), "5 bonus points over the class's 20"));
	c.attributes[0] = 31;
	CHECK(anyHas(creationErrors(t, c), "might: 31 is not in 9 to 30"));
	c.attributes = {9, 7, 7, 22, 17, 12}; // might 7 below its base gives the points back
	CHECK(pointsLeft(warrior, c.attributes) == 16);
	CHECK(creationErrors(t, c).empty());
	c.picks = {Skill::Sword, Skill::Shield};
	CHECK(anyHas(creationErrors(t, c), "'sword' is a fixed one"));
	c.picks = {Skill::Fire, Skill::Shield};
	CHECK(anyHas(creationErrors(t, c), "'fire' is not on the class's list"));
	c.picks = {Skill::Shield, Skill::Shield};
	CHECK(anyHas(creationErrors(t, c), "'shield' twice"));
	c.picks = {Skill::Shield};
	CHECK(anyHas(creationErrors(t, c), "1 picked, not 2"));
	c.name = " ";
	CHECK(anyHas(creationErrors(t, c), "name: none")); // plan party-create
	c.classId = "warrior_veteran";
	CHECK(anyHas(creationErrors(t, c), "is a promotion"));
}

TEST_CASE("creation makes a level 1 character with the four skills and full health and mana") {
	const PartyTables t = smallTables();
	const Character c = createCharacter(t, warriorChoice());
	CHECK(c.level == 1);
	CHECK(c.skill(Skill::Sword).level == 1);
	CHECK(c.skill(Skill::LightArmour).level == 1);
	CHECK(c.skill(Skill::Shield).level == 1);
	CHECK(c.skill(Skill::Bodybuilding).rank == Rank::Normal);
	CHECK(c.skill(Skill::Axe).level == 0);
	CHECK(c.healthMax == 30 + (4 + 4) + 4); // endurance 22: +4; Bodybuilding 1: + the gain 4 (plan passive-skills)
	CHECK(c.health == c.healthMax);
	CHECK(c.manaMax == 0);
}

namespace {

ItemRow worn(const char* id, Slot slot, Skill skill, std::vector<Slot> covers = {}) {
	ItemRow item;
	item.id = id;
	item.slot = slot;
	item.skill = skill;
	item.covers = covers.empty() ? std::vector<Slot>{slot} : covers;
	return item;
}

} // namespace

TEST_CASE("equipping: the skill known, the slot and the slots it covers free") {
	const PartyTables t = smallTables();
	Tables items;
	items.items = {
		worn("sword", Slot::MainHand, Skill::Sword),
		worn("spear", Slot::MainHand, Skill::Spear, {Slot::MainHand, Slot::OffHand}),
		worn("greatsword", Slot::MainHand, Skill::Sword, {Slot::MainHand, Slot::OffHand}),
		worn("shield", Slot::OffHand, Skill::Shield),
		worn("plate", Slot::Body, Skill::HeavyArmour),
		worn("leather_boots", Slot::Body, Skill::LightArmour, {Slot::Body, Slot::Feet}),
		worn("boots", Slot::Feet, Skill::LightArmour),
		worn("ring", Slot::Ring, Skill::None),
		ItemRow{.id = "apple"},
	};
	const auto item = [&](const char* id) { return *items.item(id); };
	const auto at = [](Slot s) { return static_cast<int>(s); };
	Character c = createCharacter(t, warriorChoice());
	CHECK(canEquip(items, c, item("apple"), 0) == EquipCheck::NotWorn);
	CHECK(canEquip(items, c, item("sword"), at(Slot::OffHand)) == EquipCheck::WrongSlot);
	CHECK(canEquip(items, c, item("spear"), at(Slot::MainHand)) == EquipCheck::SkillMissing);
	CHECK(canEquip(items, c, item("plate"), at(Slot::Body)) == EquipCheck::SkillMissing);
	CHECK(equip(items, c, Item{"shield"}, at(Slot::OffHand)) == EquipCheck::Ok);
	CHECK(canEquip(items, c, item("greatsword"), at(Slot::MainHand)) == EquipCheck::SlotTaken); // the shield
	CHECK(unequip(items, c, at(Slot::OffHand)).id == "shield");
	CHECK(equip(items, c, Item{"greatsword"}, at(Slot::MainHand)) == EquipCheck::Ok);
	CHECK(coveredBy(items, c, at(Slot::OffHand)) == at(Slot::MainHand));
	CHECK(canEquip(items, c, item("shield"), at(Slot::OffHand)) == EquipCheck::SlotTaken);
	CHECK(unequip(items, c, at(Slot::OffHand)).id == "greatsword"); // taken off by the hand it covers
	CHECK(c.doll[static_cast<size_t>(at(Slot::MainHand))].empty());
	CHECK(equip(items, c, Item{"boots"}, at(Slot::Feet)) == EquipCheck::Ok);
	CHECK(canEquip(items, c, item("leather_boots"), at(Slot::Body)) == EquipCheck::SlotTaken); // the feet
	for (int r = 0; r < RING_SLOTS; r++)
		CHECK(equip(items, c, Item{"ring"}, at(Slot::Ring) + r) == EquipCheck::Ok);
	CHECK(canEquip(items, c, item("ring"), at(Slot::Ring)) == EquipCheck::SlotTaken);
	CHECK(canEquip(items, c, item("ring"), DOLL_POSITIONS) == EquipCheck::WrongSlot);
}

TEST_CASE("equipping: an item's rank needs the skill at that rank or above (plan item-skill-ranks)") {
	const PartyTables t = smallTables();
	Tables items;
	ItemRow expertPlate = worn("knights_plate", Slot::Body, Skill::HeavyArmour);
	expertPlate.rank = Rank::Expert;
	items.items = {worn("plate", Slot::Body, Skill::HeavyArmour), expertPlate};
	Character c = createCharacter(t, warriorChoice());
	const int body = static_cast<int>(Slot::Body);
	c.skills[static_cast<size_t>(Skill::HeavyArmour)] = {.level = 4, .rank = Rank::Normal};
	CHECK(canEquip(items, c, *items.item("plate"), body) == EquipCheck::Ok);
	CHECK(canEquip(items, c, *items.item("knights_plate"), body) == EquipCheck::RankTooLow);
	c.skills[static_cast<size_t>(Skill::HeavyArmour)].rank = Rank::Expert;
	CHECK(canEquip(items, c, *items.item("knights_plate"), body) == EquipCheck::Ok);
	c.skills[static_cast<size_t>(Skill::HeavyArmour)].rank = Rank::Master;
	CHECK(canEquip(items, c, *items.item("knights_plate"), body) == EquipCheck::Ok);
	c.skills[static_cast<size_t>(Skill::HeavyArmour)] = {};
	CHECK(canEquip(items, c, *items.item("knights_plate"), body) == EquipCheck::SkillMissing);
}

TEST_CASE("the inventory grid: an item fits inside, over no other; moves between characters") {
	InventoryGrid a, b;
	CHECK(a.place(Item{"spear"}, 0, 0, {1, 5}));
	CHECK_FALSE(a.fits(0, 4, {2, 2})); // over the spear
	CHECK(a.fits(1, 4, {2, 2}));
	CHECK_FALSE(a.fits(GRID_WIDTH - 1, 0, {2, 1})); // out on the right
	CHECK_FALSE(a.fits(0, GRID_HEIGHT - 1, {1, 2})); // out at the bottom
	CHECK_FALSE(a.fits(-1, 0, {1, 1}));
	CHECK(a.freeCell({2, 2}) == std::pair{1, 0});
	REQUIRE(a.at(0, 3) != nullptr);
	CHECK(a.at(0, 3)->item.id == "spear");
	CHECK(a.at(1, 3) == nullptr);
	CHECK(moveItem(a, 0, 2, b, std::pair{3, 1}));
	CHECK(a.items().empty());
	REQUIRE(b.at(3, 5) != nullptr);
	CHECK(b.at(3, 5)->item.id == "spear");
	CHECK(b.place(Item{"armour"}, 4, 0, {2, 3}));
	CHECK_FALSE(moveItem(b, 3, 1, b, std::pair{4, 2})); // over the armour: stays
	CHECK(b.at(3, 1)->item.id == "spear");
	CHECK_FALSE(moveItem(a, 0, 0, b)); // nothing there
	InventoryGrid full;
	for (int x = 0; x < GRID_WIDTH; x++)
		full.place(Item{"pole"}, x, 0, {1, GRID_HEIGHT});
	CHECK_FALSE(moveItem(b, 4, 0, full)); // no room: stays
	CHECK(b.at(4, 0)->item.id == "armour");
}

TEST_CASE("the shipped party tables load, the default party follows the creation rule") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<PartyTables> t = loadPartyTables(TABLES_DIR, errors);
	CHECK(errors == std::vector<std::string>{});
	REQUIRE(t.has_value());
	CHECK(t->classes.size() == 5 * 4); // five classes, tiers 1 and 2, a Light and a Dark tier 3
	for (const ClassRow& c : t->classes)
		CHECK(t->baseClass(c).tier == 1);
	for (int s = 1; s < SKILLS; s++) // what each does, for the Skills page (plan character-skills-page)
		CHECK_FALSE(t->skill(static_cast<Skill>(s)).text.empty());
	// The armour skills by weight (plan character-skills-page).
	CHECK(t->skill(Skill::LightArmour).name == "Light armour");
	CHECK(t->skill(Skill::MediumArmour).name == "Medium armour");
	CHECK(t->skill(Skill::HeavyArmour).name == "Heavy armour");
	const Party party = defaultParty(*t);
	CHECK(party.members[0].classId == "fighter");
	CHECK(party.members[3].classId == "sorcerer");
	// The names (plan class-homelands): one Sorcerer for both sexes, a woman's name where the row has one.
	CHECK(className(*t->classRow("sorcerer"), party.members[3].sex) == "Sorcerer");
	CHECK(className(*t->classRow("sorcerer_dark"), Sex::Female) == "Ragana");
	CHECK(className(*t->classRow("sorcerer_dark"), Sex::Male) == "Raganius");
	CHECK(className(*t->classRow("herbalist_dark"), Sex::Female) == "Žiniuonė");
	CHECK(className(*t->classRow("missionary_light"), Sex::Female) == "Inquisitor");
	CHECK(className(*t->classRow("hunter_light"), Sex::Male) == "Warden of the Order");
	CHECK(className(*t->classRow("fighter_dark"), Sex::Male) == "Leitis");
	// A homeland per class, the Fighter's the player's (plan class-homelands).
	CHECK(t->classRow("fighter")->homeland == std::nullopt);
	CHECK(t->classRow("hunter")->homeland == Homeland::Slavic);
	CHECK(t->classRow("missionary")->homeland == Homeland::Germanic);
	CHECK(t->classRow("sorcerer")->homeland == Homeland::Baltic);
	CHECK(t->classRow("herbalist")->homeland == Homeland::Baltic);
	CHECK(t->classRow("herbalist_dark")->homeland == std::nullopt); // tier 1 alone has one
	for (const Character& c : party.members) {
		CHECK(c.health == c.healthMax);
		CHECK(c.healthMax > 0);
	}
	CHECK(party.members[0].manaMax == 0);
	CHECK(party.members[3].manaMax > 0);
	const std::string dump = partyDump(*t, party);
	CHECK(dump.find("Darius (male, Fighter level 1)") != std::string::npos);
	CHECK(dump.find("Eglė (female, Sorcerer level 1)") != std::string::npos);
}

TEST_CASE("the default party: four rows, the picks as skills") {
	MapErrors errors("p.tsv");
	const std::vector<CreationChoice> rows = parseDefaultParty(
		"name\tclass\tmight\tintellect\tpersonality\tendurance\taccuracy\tspeed\tskills\n"
		"A\twarrior\t1\t1\t1\t1\t1\t1\tsword axe\n",
		errors
	);
	CHECK(anyHas(errors.all(), "p.tsv: 1 characters, not 4"));
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].picks == std::vector<Skill>{Skill::Sword, Skill::Axe});
	CHECK(rows[0].portrait == 0); // no portrait column: the row's place (plan portraits)
}
