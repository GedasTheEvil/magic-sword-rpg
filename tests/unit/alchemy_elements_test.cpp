// The element essences (plan alchemy-elements): the ink mixes and their white and dark potions row by row, the ranks,
// both power rules, the timed potions (a resistance, might: amount, length, the spell and the potion, the end), the
// elements' oils and the Wasting oil's coat. The drain on a monster: fight_state_test.cpp. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/damage.h"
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
#include <optional>
#include <string>
#include <utility>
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

Character brewer(int level, Rank rank) {
	Character c = defaultParty(shipped().party).members[1]; // Rūta
	c.skills[static_cast<size_t>(Skill::Alchemy)] = {level, rank};
	c.health = c.healthMax = 1000;
	return c;
}

struct Element {
	std::string id;
	Resistance resistance;
	DamageType type;
};
const std::vector<Element>& elements() {
	static const std::vector<Element> all = {
		{"fire", Resistance::Fire, DamageType::Fire},
		{"air", Resistance::Air, DamageType::Air},
		{"water", Resistance::Water, DamageType::Water},
		{"earth", Resistance::Earth, DamageType::Earth},
		{"body", Resistance::Body, DamageType::Body},
	};
	return all;
}
constexpr double NOW = 1000.0;

} // namespace

TEST_CASE("alchemy-elements: the inks mix to the element essences, each with white and dark; the rows and ranks") {
	const auto row = [](const std::string& a, const std::string& b, const std::string& result, Rank rank) {
		CAPTURE(result);
		const AlchemyRow* mix = T().mix(a, b);
		REQUIRE(mix != nullptr);
		CHECK(mix == T().mix(b, a));
		CHECK(mix->result == result);
		CHECK(mix->rank == rank);
	};
	row("essence_health", "essence_poison", "essence_fire", Rank::Normal);
	row("essence_magic", "essence_poison", "essence_earth", Rank::Normal);
	row("essence_health", "essence_magic", "essence_body", Rank::Normal);
	row("essence_earth", "essence_magic", "essence_water", Rank::Expert);
	row("essence_body", "essence_magic", "essence_air", Rank::Expert);
	for (const Element& e : elements()) {
		row("essence_" + e.id, "potion_white", "potion_resist_" + e.id, Rank::Expert);
		row("essence_" + e.id, "potion_dark", e.id + "_oil", Rank::Expert);
	}
	row("essence_health", "potion_dark", "wasting_oil", Rank::Expert);
	CHECK(T().mix("essence_magic", "potion_dark") == nullptr); // a mana drain, once monsters have mana
	CHECK(T().mix("essence_earth", "essence_poison") == nullptr); // yellow-green, the poison resistance's
	Rng rng;
	Character normal = brewer(20, Rank::Normal);
	CHECK(
		brew(T(), normal, {.id = "essence_fire"}, {.id = "potion_white"}, rng).outcome == BrewOutcome::Exploded
	); // below the row's rank
}

TEST_CASE("alchemy-elements: a reagent's power adds to the brewer's; two potions: the higher of theirs and the mean") {
	Tables tables = T();
	const Character c = brewer(3, Rank::Expert); // 6
	const auto power = [&](const Item& a, const Item& b) { return brewPower(tables, c, a, b); };
	const Item bottle{.id = "empty_bottle"};
	CHECK(power({.id = "bilberry"}, bottle) == 7);
	for (const ItemRow& row : T().items)
		if (row.kind == ItemKind::Reagent)
			CHECK(row.power == 1);
	std::ranges::find(tables.items, "bilberry", &ItemRow::id)->power = 5;
	CHECK(power({.id = "bilberry"}, bottle) == 11);
	const auto potions = [&](int a, int b) {
		return power({.id = "essence_fire", .power = a}, {.id = "potion_white", .power = b});
	};
	CHECK(potions(0, 0) == 6);
	CHECK(potions(7, 7) == 7);
	CHECK(potions(20, 1) == 10); // 10.5, rounded down
	CHECK(potions(1, 12) == 6); // 6.5
	CHECK(potions(4, 5) == 6);
	Rng rng;
	Character expert = c;
	const Brew b = brew(T(), expert, {.id = "potion_white", .power = 9}, {.id = "essence_fire", .power = 11}, rng);
	CHECK(b.result == Item{.id = "potion_resist_fire", .power = 10});
}

TEST_CASE("alchemy-elements: a resistance potion raises its own resistance for 30 minutes a power") {
	for (const Element& e : elements()) {
		CAPTURE(e.id);
		GameState g;
		g.party = defaultParty(shipped().party);
		Character& c = g.party.members[0];
		const int before = currentResistance(T(), c, e.resistance);
		std::vector<int> others;
		for (const Element& o : elements())
			others.push_back(currentResistance(T(), c, o.resistance));
		const Item potion{.id = "potion_resist_" + e.id, .power = 8};
		CHECK(drink(T(), c, potion, NOW).drank);
		CHECK(currentResistance(T(), c, e.resistance) == before + 9); // 5 + 8 / 2
		for (size_t i = 0; i < elements().size(); i++)
			if (elements()[i].id != e.id)
				CHECK(currentResistance(T(), c, elements()[i].resistance) == others[i]);
		CHECK(characterResistance(T(), c, e.type) == before + 9);
		g.time.minutes = NOW + 239.9;
		CHECK(endBuffs(T(), g).empty());
		g.time.minutes = NOW + 240.0;
		CHECK(endBuffs(T(), g) == std::vector<std::string>{"Potion of " + e.id + " resistance ends"});
		CHECK(currentResistance(T(), c, e.resistance) == before);
	}
	const ItemInfoBox box = itemInfoBox(T(), shipped().party, Item{.id = "potion_resist_fire", .power = 8});
	CHECK(std::ranges::contains(box.lines, "Fire resistance +9 for 4 h"));
	CHECK(std::ranges::contains(itemInfoBox(T(), shipped().party, Item{.id = "bilberry"}).lines, "Power: 1"));
}

TEST_CASE("alchemy-elements: of a spell's and a potion's resistance the stronger counts; drunk again, renewed") {
	Character c = defaultParty(shipped().party).members[0];
	const int before = currentResistance(T(), c, Resistance::Fire);
	addBuff(c.buffs, Buff{"fire_resistance", SpellEffect::Resist, Skill::Fire, Rank::Normal, 7, NOW + 600.0});
	CHECK(currentResistance(T(), c, Resistance::Fire) == before + 7);
	REQUIRE(drink(T(), c, {.id = "potion_resist_fire", .power = 2}, NOW).drank); // 6
	CHECK(currentResistance(T(), c, Resistance::Fire) == before + 7);
	REQUIRE(drink(T(), c, {.id = "potion_resist_fire", .power = 10}, NOW).drank); // 10, in the weaker one's place
	CHECK(c.buffs.size() == 2);
	CHECK(currentResistance(T(), c, Resistance::Fire) == before + 10);
	CHECK(statInfo(T(), shipped().party, c, StatRow::Fire).ends_with("\n+10 from the Potion of fire resistance"));
	std::erase_if(c.buffs, [](const Buff& b) { return b.spell == "potion_resist_fire"; });
	CHECK(currentResistance(T(), c, Resistance::Fire) == before + 7); // the spell's is still on
}

TEST_CASE("alchemy-elements: the Potion of might: might up for its time, a bought one's power 10") {
	Character c = defaultParty(shipped().party).members[0];
	const int before = currentAttribute(T(), c, Attribute::Might);
	const int bonus = meleeAttack(T(), shipped().party, c).might;
	const Item bought = knownItem(*T().item("potion_might"));
	CHECK(bought.power == 10);
	REQUIRE(drink(T(), c, bought, NOW).drank);
	CHECK(currentAttribute(T(), c, Attribute::Might) == before + 5);
	CHECK(meleeAttack(T(), shipped().party, c).might > bonus);
	CHECK(currentAttribute(T(), c, Attribute::Endurance) == c.attribute(Attribute::Endurance));
	CHECK(c.buffs.at(0).until == doctest::Approx(NOW + 300.0));
	CHECK(statInfo(T(), shipped().party, c, StatRow::Might).ends_with("\n+5 from the Potion of might"));
	// An old save's has no power: it lasts as one of power 1.
	CHECK(potionBuffs(*T().item("potion_might"), 0, NOW).at(0).until == doctest::Approx(NOW + 30.0));
	CHECK(potionBuffs(*T().item("potion_healing"), 10, NOW).empty());
}

TEST_CASE("alchemy-elements: the elements' oils add their damage a hit; the Wasting oil a drain, no damage") {
	Character c = defaultParty(shipped().party).members[0];
	Item& sword = c.doll[static_cast<size_t>(Slot::MainHand)];
	sword = Item{"sword"};
	Rng rng;
	for (const Element& e : elements()) {
		CAPTURE(e.id);
		REQUIRE(coatWeapon(T(), c, sword, {.id = e.id + "_oil", .power = 10}, NOW).done);
		CHECK(sword.coat == Coat{e.type, 4, NOW + 160});
		const std::vector<DamagePart> parts = rollEnchantmentDamage(T(), c, Blow::Melee, rng);
		REQUIRE(parts.size() == 1);
		CHECK(parts[0].type == e.type);
		CHECK(parts[0].amount == 4);
		CHECK_FALSE(parts[0].drain);
	}
	REQUIRE(coatWeapon(T(), c, sword, {.id = "wasting_oil", .power = 10}, NOW).done);
	CHECK(sword.coat == Coat{DamageType::Poison, 2, NOW + 160, true});
	const std::vector<DamagePart> parts = rollEnchantmentDamage(T(), c, Blow::Melee, rng);
	REQUIRE(parts.size() == 1);
	CHECK(parts[0].drain);
	CHECK(parts[0].amount == 2);
	CHECK(
		oilText(*T().item("wasting_oil"), 10) ==
		"Coats a weapon: a hit drains 2 health every 3 s for 30 s; lasts 2 h 40 min"
	);
	CHECK(coatText(sword.coat, NOW + 100) == "Coated: a hit drains 2 health every 3 s for 30 s, 1 h left");
	Party p = defaultParty(shipped().party);
	p.members[0] = c;
	CHECK(expireCoats(T(), p, NOW + 160) == std::vector<std::string>{"The wasting on Darius's Bronze sword wears off"});
}
