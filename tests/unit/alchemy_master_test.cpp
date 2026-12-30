// The master potions (plan alchemy-master): the five rows, the attack, damage and armour potions beside Bless and Stone
// Skin, the two resistances in one, hardening (who it refuses, the drop, the breaks spared), the save round trip. The
// Herbalist's last lot: promotion_quests_test.cpp. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/weapon_oils.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/party_tables.h"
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
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p};
	}();
	return s;
}
const Tables& T() { return shipped().tables; }
Character member(int i) { return defaultParty(shipped().party).members[static_cast<size_t>(i)]; }
Item& hand(Character& c) { return c.doll[static_cast<size_t>(Slot::MainHand)]; }
constexpr double NOW = 1000.0;
const Item TEMPERING{.id = "tempering_oil", .power = 20};

} // namespace

TEST_CASE("alchemy-master: each mix at master, an explosion for an expert") {
	const auto row = [](const std::string& a, const std::string& b, const std::string& result) {
		CAPTURE(result);
		const AlchemyRow* mix = T().mix(a, b);
		REQUIRE(mix != nullptr);
		CHECK(mix == T().mix(b, a));
		CHECK(mix->result == result);
		CHECK(mix->rank == Rank::Master);
		Rng rng;
		Character c = member(1);
		c.health = c.healthMax = 1000;
		const Item one{.id = a, .power = 10}, other{.id = b, .power = 12};
		c.skills[static_cast<size_t>(Skill::Alchemy)] = {7, Rank::Expert};
		CHECK(brew(T(), c, one, other, rng).outcome == BrewOutcome::Exploded);
		c.skills[static_cast<size_t>(Skill::Alchemy)] = {7, Rank::Master};
		const Brew made = brew(T(), c, one, other, rng);
		CHECK(made.outcome == BrewOutcome::Brewed);
		CHECK(made.result == Item{.id = result, .power = 21});
	};
	row("essence_fire", "essence_air", "potion_attack");
	row("essence_fire", "essence_body", "potion_damage");
	row("essence_earth", "essence_body", "potion_armour");
	row("potion_resist_fire", "potion_resist_water", "potion_resist_fire_water");
	row("essence_fire", "essence_water", "tempering_oil");
}

TEST_CASE("alchemy-master: attack, damage and armour up for 30 minutes a power; of a spell and a potion the stronger") {
	GameState g;
	g.party = defaultParty(shipped().party);
	Character& c = g.party.members[0];
	hand(c) = Item{"sword"};
	c.doll[static_cast<size_t>(Slot::Ranged)] = Item{"bow"};
	const PartyTables& P = shipped().party;
	const Attack blow = meleeAttack(T(), P, c), shot = rangedAttack(T(), P, c);
	const int armour = armourClass(T(), P, c).spells;

	addBuff(c.buffs, Buff{"bless", SpellEffect::Bless, Skill::Spirit, Rank::Normal, 9, NOW + 6000.0});
	REQUIRE(drink(T(), c, {.id = "potion_attack", .power = 4}, NOW).drank); // 5 + 4 / 2
	CHECK(meleeAttack(T(), P, c).bonus() == blow.bonus() + 9);
	REQUIRE(drink(T(), c, {.id = "potion_attack", .power = 10}, NOW).drank);
	CHECK(meleeAttack(T(), P, c).bonus() == blow.bonus() + 10);
	CHECK(rangedAttack(T(), P, c).bonus() == shot.bonus() + 10);
	CHECK(statInfo(T(), P, c, StatRow::Attack).ends_with("\n+10 from the Potion of the falcon"));

	REQUIRE(drink(T(), c, {.id = "potion_damage", .power = 10}, NOW).drank); // 2 + 10 / 4
	CHECK(meleeAttack(T(), P, c).damageMin == blow.damageMin + 4);
	CHECK(meleeAttack(T(), P, c).damageMax == blow.damageMax + 4);
	CHECK(rangedAttack(T(), P, c).damageMax == shot.damageMax + 4);
	for (const Blow b : {Blow::Melee, Blow::Shot}) { // what a hit does is what the page says
		const Attack a = b == Blow::Melee ? meleeAttack(T(), P, c) : rangedAttack(T(), P, c);
		Rng rng;
		int lo = 1000, hi = 0;
		for (int i = 0; i < 2000; i++) {
			const int d = rollBlowDamage(T(), P, c, b, rng);
			lo = std::min(lo, d);
			hi = std::max(hi, d);
		}
		CHECK(lo == a.damageMin);
		CHECK(hi == a.damageMax);
	}
	CHECK(statInfo(T(), P, c, StatRow::Damage).contains("+4 from the Potion of the bear"));
	CHECK(statInfo(T(), P, c, StatRow::ShootDamage).contains("+4 from the Potion of the bear"));

	REQUIRE(drink(T(), c, {.id = "potion_armour", .power = 10}, NOW).drank);
	CHECK(armourClass(T(), P, c).spells == armour + 10);
	CHECK(statInfo(T(), P, c, StatRow::ArmourClass).ends_with("\n+10 from the Potion of oak bark"));

	g.time.minutes = NOW + 299.0;
	CHECK(endBuffs(T(), g).empty());
	g.time.minutes = NOW + 300.0;
	CHECK(endBuffs(T(), g).size() == 3);
	CHECK(meleeAttack(T(), P, c).bonus() == blow.bonus() + 9); // Bless is still on
	CHECK(statInfo(T(), P, c, StatRow::Attack).ends_with("\n+9 from Bless"));
	CHECK(meleeAttack(T(), P, c).damageMax == blow.damageMax);
	CHECK(armourClass(T(), P, c).spells == armour);
}

TEST_CASE("alchemy-master: one potion, two resistances, renewed and ended together") {
	GameState g;
	g.party = defaultParty(shipped().party);
	Character& c = g.party.members[0];
	const int fire = currentResistance(T(), c, Resistance::Fire), water = currentResistance(T(), c, Resistance::Water);
	const Item steam{.id = "potion_resist_fire_water", .power = 6};
	REQUIRE(drink(T(), c, steam, NOW).drank);
	REQUIRE(drink(T(), c, steam, NOW + 10).drank);
	CHECK(c.buffs.size() == 2);
	CHECK(currentResistance(T(), c, Resistance::Fire) == fire + 8);
	CHECK(currentResistance(T(), c, Resistance::Water) == water + 8);
	g.time.minutes = NOW + 190.0;
	CHECK(endBuffs(T(), g) == std::vector<std::string>{"Potion of steam ends"});
	CHECK(currentResistance(T(), c, Resistance::Water) == water);
	CHECK(potionText(*T().item("potion_resist_fire_water"), 6) == "Fire and water resistance +8 for 3 h");
	CHECK(potionText(*T().item("potion_attack"), 6) == "Attack +8 for 3 h");
	CHECK(potionText(*T().item("potion_armour"), 6) == "Armour class +8 for 3 h");
}

TEST_CASE("alchemy-master: the Tempering oil hardens a weapon, armour or a jewel, and refuses the rest") {
	const ItemRow& oil = *T().item("tempering_oil");
	for (const char* id : {"sword", "bow", "leather_armour", "round_shield", "ring_gem", "amulet"})
		CHECK(hardens(oil, *T().item(id)));
	for (const char* id : {"potion_healing", "bilberry", "whetstone"})
		CHECK_FALSE(hardens(oil, *T().item(id)));
	CHECK_FALSE(hardens(*T().item("poison_oil"), *T().item("sword")));

	Character c = member(0);
	Item ring{"ring_gem"};
	CHECK(hardenItem(T(), c, ring, TEMPERING).done);
	CHECK(ring.hardened);
	const Coating again = hardenItem(T(), c, ring, TEMPERING);
	CHECK_FALSE(again.done);
	CHECK(again.text.ends_with(" is hardened already"));
	Item sword{"sword"};
	sword.broken = true;
	CHECK(hardenItem(T(), c, sword, TEMPERING).text == "The Bronze sword is broken: mend it first");
	CHECK_FALSE(sword.hardened);
	sword.broken = false;
	c.conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK_FALSE(hardenItem(T(), c, sword, TEMPERING).done);
	CHECK_FALSE(sword.hardened);
	sword.hardened = true;
	CHECK(std::ranges::contains(itemInfoBox(T(), shipped().party, sword).lines, "Hardened"));
	CHECK_FALSE(std::ranges::contains(itemInfoBox(T(), shipped().party, Item{"sword"}).lines, "Hardened"));
}

TEST_CASE("alchemy-master: a hardened item stays whole at four of five hits that would break it") {
	Rng rng;
	int broke = 0;
	constexpr int HITS = 20000;
	for (int i = 0; i < HITS; i++) {
		Character c;
		hand(c) = Item{"sword"};
		hand(c).hardened = true;
		const int p = breakWorn(c, 100, rng);
		CHECK((p >= 0) == hand(c).broken);
		broke += hand(c).broken ? 1 : 0;
	}
	CHECK(broke > HITS * 19 / 100);
	CHECK(broke < HITS * 21 / 100);
}
