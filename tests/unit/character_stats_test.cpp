// The Stats page's rules (plan character-stats-page): the gear bonus (worn, identified items only), current / base,
// the maxima and their clamp, armour class, attack and damage, the experience a level needs, the page's rows and
// layout, the six resistances and the ages in the tables. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/item.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/rules/class_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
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

// Darius, the default fighter: might 25 (+5), accuracy 17 (+2), speed 12 (-1); sword, light armour, shield,
// bodybuilding.
Character darius() { return defaultParty(P()).members[0]; }

Item identified(const char* id, const char* enchantment = "", int amount = 0) {
	Item item = foundItem(T(), id, enchantment, amount);
	item.identified = true;
	return item;
}

Item& slot(Character& c, Slot s) { return c.doll[static_cast<size_t>(s)]; }
Item& ring(Character& c, int n) { return c.doll[static_cast<size_t>(Slot::Ring) + static_cast<size_t>(n)]; }

} // namespace

TEST_CASE("the gear bonus: worn and identified items only, summed per effect") {
	Character c = darius();
	CHECK(gearBonus(T(), c, Effect::Might) == 0);
	ring(c, 0) = foundItem(T(), "ring_gem", "of_might", 3); // found unidentified: its magic is off
	CHECK_FALSE(ring(c, 0).identified);
	CHECK(gearBonus(T(), c, Effect::Might) == 0);
	CHECK(currentAttribute(T(), c, Attribute::Might) == 25);
	ring(c, 0).identified = true;
	ring(c, 1) = identified("ring_gem", "of_might", 2);
	CHECK(gearBonus(T(), c, Effect::Might) == 5);
	CHECK(currentAttribute(T(), c, Attribute::Might) == 30);
	CHECK(c.attribute(Attribute::Might) == 25); // the base stays
	const std::vector<GearPart> parts = gearParts(T(), c, Effect::Might);
	REQUIRE(parts.size() == 2);
	CHECK(parts[0].item == "Gem ring of Might");
	CHECK(parts[0].amount == 3);
	// In the grid it does nothing.
	Character carried = darius();
	carried.inventory.place(identified("ring_gem", "of_might", 3), 0, 0, {1, 1});
	CHECK(gearBonus(T(), carried, Effect::Might) == 0);
	// A resistance: the class's base plus the gear.
	slot(c, Slot::Body) = identified("leather_armour", "of_fire_ward", 12);
	CHECK(c.resist[static_cast<size_t>(Resistance::Fire)] == 0);
	CHECK(currentResistance(T(), c, Resistance::Fire) == 12);
	CHECK(currentResistance(T(), c, Resistance::Air) == 0);
}

TEST_CASE("the maxima follow the gear; health and mana clamp when it comes off") {
	Character c = darius();
	updateMaxima(T(), P(), c);
	const int plain = c.healthMax;
	CHECK(c.health == plain);
	slot(c, Slot::Neck) = identified("amulet", "of_health", 7);
	updateMaxima(T(), P(), c);
	CHECK(c.healthMax == plain + 7);
	CHECK(c.health == plain); // putting it on heals nothing
	c.health = c.healthMax;
	slot(c, Slot::Neck) = {};
	updateMaxima(T(), P(), c);
	CHECK(c.healthMax == plain);
	CHECK(c.health == plain); // clamped
	// Endurance from the gear counts too: a ring of Might does not, health follows endurance alone.
	ring(c, 0) = identified("ring_gem", "of_might", 5);
	updateMaxima(T(), P(), c);
	CHECK(c.healthMax == plain);
	CHECK(c.manaMax == 0); // the fighter casts nothing
}

TEST_CASE("armour class: the armour worn, its skills, the speed's bonus; the base without enchantments") {
	Character c = darius();
	CHECK(armourClass(T(), P(), c).total() == 0); // speed 12 is -1: never below 0
	CHECK(armourClass(T(), P(), c).speed == -1);
	slot(c, Slot::Body) = identified("leather_armour"); // 6, leather skill 1
	ArmourClass ac = armourClass(T(), P(), c);
	CHECK(ac.items == 6);
	CHECK(ac.skills == 1);
	CHECK(ac.total() == 6);
	slot(c, Slot::OffHand) = identified("round_shield"); // 4, shield skill 1
	slot(c, Slot::Head) = identified("iron_helm", "of_protection", 3); // 3, no skill, +3 enchanted
	ac = armourClass(T(), P(), c);
	CHECK(ac.items == 6 + 4 + 3);
	CHECK(ac.skills == 2);
	CHECK(ac.enchantments == 3);
	CHECK(ac.total() == 13 + 2 + 3 - 1);
	CHECK(armourClass(T(), P(), c, false).total() == 13 + 2 - 1);
	slot(c, Slot::Head).identified = false;
	CHECK(armourClass(T(), P(), c).total() == armourClass(T(), P(), c, false).total());
}

TEST_CASE("attack and damage: the weapon, accuracy, the skill; might on melee, not on a shot (MM7's)") {
	Character c = darius();
	Attack fist = meleeAttack(T(), P(), c);
	CHECK(fist.bonus() == 2); // accuracy 17
	CHECK(fist.damageMin == 1 + 5);
	CHECK(fist.damageMax == 3 + 5);
	slot(c, Slot::MainHand) = identified("sword"); // 3d3 +4, sword skill 1
	const Attack sword = meleeAttack(T(), P(), c);
	CHECK(sword.skill == 1);
	CHECK(sword.bonus() == 3 + 4);
	CHECK(sword.damageMin == 3 + 4 + 5);
	CHECK(sword.damageMax == 9 + 4 + 5);
	CHECK_FALSE(rangedAttack(T(), P(), c).possible);
	slot(c, Slot::Ranged) = identified("composite_bow"); // 2d4, attack 2, no bow skill
	const Attack shot = rangedAttack(T(), P(), c);
	CHECK(shot.possible);
	CHECK(shot.bonus() == 2 + 2);
	CHECK(shot.damageMin == 2 + 2);
	CHECK(shot.damageMax == 8 + 2);
	// A weak character's damage never goes below 1.
	Character egle = defaultParty(P()).members[3]; // might 7: -3
	CHECK(meleeAttack(T(), P(), egle).damageMin == 1);
}

TEST_CASE("experience: MM's steps, enough to train shows") {
	CHECK(experienceFor(1) == 0);
	CHECK(experienceFor(2) == 1000);
	CHECK(experienceFor(3) == 3000);
	CHECK(experienceFor(4) == 6000);
	Character c = darius();
	CHECK_FALSE(canTrain(c));
	c.experience = 1000;
	CHECK(canTrain(c));
	CHECK(statLine(T(), P(), c, StatRow::Experience).tone == StatTone::Up);
}

TEST_CASE("the page's rows: current over base green above, red below; the info box names the gear") {
	Character c = darius();
	ring(c, 0) = identified("ring_gem", "of_might", 3);
	const StatLine might = statLine(T(), P(), c, StatRow::Might);
	CHECK(might.label == "Might");
	CHECK(might.value == "28");
	CHECK(might.base == "25");
	CHECK(might.tone == StatTone::Up);
	CHECK(statLine(T(), P(), c, StatRow::Speed).tone == StatTone::Plain);
	const std::string info = statInfo(T(), P(), c, StatRow::Might);
	CHECK(info.starts_with("Might 28 / 25: bonus +5"));
	CHECK(info.find("+3 from the Gem ring of Might") != std::string::npos);
	CHECK(statLine(T(), P(), c, StatRow::Shoot).value == "N/A");
	CHECK(statLine(T(), P(), c, StatRow::Damage).value == "6 - 8");
	CHECK(statLine(T(), P(), c, StatRow::Age).value == "26");
	const StatLine condition = statLine(T(), P(), c, StatRow::Condition);
	CHECK(condition.value == "Good");
	CHECK(condition.colour.has_value());
	CHECK(statLine(T(), P(), c, StatRow::Poison).label == "Poison");
	for (int r = 0; r < STAT_ROWS; r++) {
		CAPTURE(r);
		CHECK_FALSE(statLine(T(), P(), c, static_cast<StatRow>(r)).label.empty());
		CHECK_FALSE(statInfo(T(), P(), c, static_cast<StatRow>(r)).empty());
	}
}

TEST_CASE("the Stats page: in the grid's place, two columns of three panels, a row each; no grid under it") {
	const CharacterScreenLayout l = characterScreen(CharacterPage::Stats);
	for (const bool flat : {false, true}) { // plan light-path-resistances: three rows more
		CAPTURE(flat);
		const StatsPageLayout page = statsPage(l, flat);
		CHECK(page.header.within(l.grid));
		for (size_t p = 0; p < page.panels.size(); p++) {
			CAPTURE(p);
			CHECK(page.panels[p].within(l.grid));
			CHECK_FALSE(page.panels[p].overlaps(page.header));
			for (size_t q = 0; q < p; q++)
				CHECK_FALSE(page.panels[p].overlaps(page.panels[q]));
		}
		for (int r = 0; r < STAT_ROWS; r++) {
			CAPTURE(r);
			const ui::Rect& row = page.rows[static_cast<size_t>(r)];
			if (!flat && static_cast<StatRow>(r) >= FIRST_FLAT) {
				CHECK(row.w == 0.f);
				continue;
			}
			CHECK(std::ranges::any_of(page.panels, [&](const ui::Rect& p) { return row.within(p); }));
			CHECK(row.w > 0.f);
			CHECK(statRowAt(page, row.cx(), row.cy()) == static_cast<StatRow>(r));
		}
		CHECK(statRowAt(page, page.header.cx(), page.header.cy()) == std::nullopt);
	}
	// The grid is not there: nothing is picked up or dropped on it.
	CHECK(gridCellAt(l, l.grid.cx(), l.grid.cy()) == std::nullopt);
	CHECK(gridCellAt(characterScreen(), l.grid.cx(), l.grid.cy()).has_value());
}

TEST_CASE("light-path-resistances: a flat resistance's line and info box") {
	Character c = darius();
	changeClass(P(), c, *P().classRow("fighter_light"));
	const StatLine mind = statLine(T(), P(), c, StatRow::Mind);
	CHECK(mind.label == "Mind");
	CHECK(mind.value == "50%");
	CHECK(mind.base.empty());
	CHECK(statLine(T(), P(), c, StatRow::Spirit).value == "20%");
	CHECK(statLine(T(), P(), c, StatRow::Dark).value == "15%");
	CHECK(statInfo(T(), P(), c, StatRow::Dark).starts_with("Dark resistance 15%: less dark damage taken"));
}

TEST_CASE("the tables: six resistances a class, an age per tier 1 class kept by its promotions") {
	const ClassRow* missionary = P().classRow("missionary");
	const ClassRow* missionaryLight = P().classRow("missionary_light");
	REQUIRE(missionary != nullptr);
	REQUIRE(missionaryLight != nullptr);
	CHECK(missionary->age > 0);
	CHECK(missionaryLight->age == missionary->age);
	CHECK(RESISTANCES == 6);
	// The default party's ages, and a made character's from its class.
	CHECK(defaultParty(P()).members[0].age == 26);
	CreationChoice choice = P().defaultParty[0];
	choice.age = 0;
	CHECK(createCharacter(P(), choice).age == P().classRow("fighter")->age);
	// The enchantments: no luck, poison and body resistances.
	CHECK(std::ranges::find(EFFECT_NAMES, std::string_view("luck")) == EFFECT_NAMES.end());
	CHECK(std::ranges::find(EFFECT_NAMES, std::string_view("resist_poison")) != EFFECT_NAMES.end());
}
