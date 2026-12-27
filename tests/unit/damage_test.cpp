// Damage types and the one damage path to a character (plan fight-damage-paths, src/rules/damage.h): a school's
// damage type and the resistance against it from one table; damageCharacter cuts the damage by the resistance to its
// type (physical: none), and a character with no resistance to a type takes it all.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/rule_names.h"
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

// Darius with 100 health and the resistances given (by Resistance), no buff, no gear.
Character darius(int fire, int poison = 0) {
	Character c = defaultParty(shipped().party).members[0];
	c.doll = {};
	c.buffs.clear();
	c.resist = {};
	c.resist[static_cast<size_t>(Resistance::Fire)] = fire;
	c.resist[static_cast<size_t>(Resistance::Poison)] = poison;
	c.healthMax = c.health = 100;
	return c;
}

} // namespace

TEST_CASE("fight-damage-paths: the school to damage type to resistance table") {
	CHECK(schoolDamage(Skill::Fire) == DamageType::Fire);
	CHECK(schoolDamage(Skill::Air) == DamageType::Air);
	CHECK(schoolDamage(Skill::Water) == DamageType::Water);
	CHECK(schoolDamage(Skill::Earth) == DamageType::Earth);
	CHECK(schoolDamage(Skill::Spirit) == DamageType::Spirit);
	CHECK(schoolDamage(Skill::Mind) == DamageType::Mind);
	CHECK(schoolDamage(Skill::Body) == DamageType::Body);
	CHECK(schoolDamage(Skill::Light) == DamageType::Light);
	CHECK(schoolDamage(Skill::Dark) == DamageType::Dark);
	CHECK(schoolDamage(Skill::None) == DamageType::Physical);
	CHECK(schoolDamage(Skill::Sword) == DamageType::Physical); // no school
	// The resistance against each type; the school whose Resist spell adds to it.
	CHECK(DAMAGE_KINDS[static_cast<size_t>(DamageType::Fire)].resistance == Resistance::Fire);
	CHECK(DAMAGE_KINDS[static_cast<size_t>(DamageType::Poison)].resistance == Resistance::Poison);
	CHECK_FALSE(DAMAGE_KINDS[static_cast<size_t>(DamageType::Physical)].resistance);
	CHECK_FALSE(DAMAGE_KINDS[static_cast<size_t>(DamageType::Mind)].resistance);
	CHECK(resistanceSchool(Resistance::Water) == Skill::Water);
	CHECK(resistanceSchool(Resistance::Body) == Skill::Body);
	CHECK(resistanceSchool(Resistance::Poison) == Skill::None);
	// Each resistance has its damage type.
	for (int r = 0; r < RESISTANCES; r++)
		CHECK(std::ranges::any_of(DAMAGE_KINDS, [&](const DamageKind& k) {
			return k.resistance == static_cast<Resistance>(r);
		}));
}

TEST_CASE("fight-damage-paths: a character's resistance by damage type: the current one, 0 where it has none") {
	const Tables& t = shipped().tables;
	Character c = darius(20, 5);
	CHECK(characterResistance(t, c, DamageType::Fire) == 20);
	CHECK(characterResistance(t, c, DamageType::Poison) == 5);
	CHECK(characterResistance(t, c, DamageType::Physical) == 0);
	CHECK(characterResistance(t, c, DamageType::Mind) == 0);
	addBuff(c.buffs, Buff{"fire_resistance", SpellEffect::Resist, Skill::Fire, Rank::Normal, 7, 1000.0});
	CHECK(characterResistance(t, c, DamageType::Fire) == 27); // the spell adds (currentResistance)
	CHECK(characterResistance(t, c, DamageType::Water) == 0); // to its own school's alone
}

TEST_CASE("fight-damage-paths: damageCharacter cuts the damage by the resistance to its type, physical not at all") {
	const Tables& t = shipped().tables;
	Character c = darius(50, 200);
	CHECK(damageCharacter(t, c, DamageType::Physical, 10) == 10); // a bite: as before, whatever the resistances
	CHECK(c.health == 90);
	CHECK(damageCharacter(t, c, DamageType::Fire, 9) == 4); // 50: half, rounded down
	CHECK(c.health == 86);
	CHECK(damageCharacter(t, c, DamageType::Poison, 30) == 0); // 100 or more: none
	CHECK(damageCharacter(t, c, DamageType::Mind, 6) == 6); // no resistance to mind
	CHECK(damageCharacter(t, c, DamageType::Fire, -5) == 0); // never a heal
	CHECK(c.health == 80);
	CHECK(damageCharacter(t, c, DamageType::Physical, 80) == 80);
	CHECK(c.conditions.test(static_cast<size_t>(Condition::Unconscious))); // the conditions follow
}

TEST_CASE("light-path-resistances: a Light tier 3 class's flat 50, 20 and 15 % of mind, spirit and dark; no other's") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	for (const ClassRow& row : pt.classes) {
		CAPTURE(row.id);
		Character c = darius(0);
		changeClass(pt, c, row);
		const bool light = row.path == Path::Light;
		CHECK(hasFlatResistance(c) == light);
		CHECK(characterResistance(t, c, DamageType::Mind) == (light ? 50 : 0));
		CHECK(characterResistance(t, c, DamageType::Spirit) == (light ? 20 : 0));
		CHECK(characterResistance(t, c, DamageType::Dark) == (light ? 15 : 0));
		CHECK(characterResistance(t, c, DamageType::Light) == 0);
		CHECK(characterResistance(t, c, DamageType::Physical) == 0);
	}
	Character c = darius(0);
	changeClass(pt, c, *pt.classRow("fighter_light"));
	CHECK(damageCharacter(t, c, DamageType::Mind, 10) == 5);
	CHECK(damageCharacter(t, c, DamageType::Spirit, 10) == 8);
	CHECK(damageCharacter(t, c, DamageType::Dark, 20) == 17);
	// Not saved: the class gives them again after a load (followMaxima).
	c.flatResist = {};
	updateMaxima(t, pt, c);
	CHECK(hasFlatResistance(c));
}
