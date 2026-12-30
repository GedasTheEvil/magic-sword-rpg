// Broken items and the Repair skill (plan repair-skill): the break roll on a landed hit, what a broken item gives
// (nothing), the repair difficulty and power per rank, the party's best repairer, the shops' mending and fee, the
// broken sale price and the `!` of an item cell. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/item.h"
#include "../../src/rules/shops.h"
#include "../../src/world/item_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

const Tables& tables() {
	static const Tables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> loaded = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

const PartyTables& partyTables() {
	static const PartyTables t = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> loaded = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *loaded;
	}();
	return t;
}

constexpr auto at(Slot s) { return static_cast<size_t>(s); }

// The default party, no Repair skill, nothing worn, empty grids.
Party party() {
	Party p = defaultParty(partyTables());
	for (Character& c : p.members) {
		c.skills[static_cast<size_t>(Skill::Repair)] = {};
		c.doll = {};
		c.inventory = {};
	}
	return p;
}

Item broken(const char* id) {
	Item it{id};
	it.broken = true;
	return it;
}

} // namespace

TEST_CASE("repair-skill: a hit breaks one unbroken worn item at the monster's chance") {
	Rng rng(7);
	Character c = party().members[0];
	c.doll[at(Slot::MainHand)] = Item{"sword"};
	c.doll[at(Slot::Body)] = Item{"leather_armour"};
	SUBCASE("0: never") {
		for (int i = 0; i < 200; i++)
			CHECK(breakWorn(c, 0, rng) == -1);
		CHECK_FALSE(c.doll[at(Slot::MainHand)].broken);
	}
	SUBCASE("100: always, an unbroken one each time, then none left") {
		const int first = breakWorn(c, 100, rng);
		REQUIRE(first >= 0);
		CHECK(c.doll[static_cast<size_t>(first)].broken);
		const int second = breakWorn(c, 100, rng);
		REQUIRE(second >= 0);
		CHECK(second != first);
		CHECK(breakWorn(c, 100, rng) == -1); // both broken
	}
	SUBCASE("nothing worn: nothing breaks") {
		Character bare = party().members[0];
		CHECK(breakWorn(bare, 100, rng) == -1);
	}
}

TEST_CASE("repair-skill: a broken item gives no armour, damage or enchantment") {
	Character c = party().members[0];
	c.doll[at(Slot::Body)] = Item{"plate_armour"};
	c.doll[at(Slot::MainHand)] = Item{"sword"};
	c.doll[at(Slot::Neck)] = Item{"amulet", "of_might", 3};
	const int armour = armourClass(tables(), partyTables(), c).items;
	const Attack sword = meleeAttack(tables(), partyTables(), c);
	CHECK(armour >= 16);
	CHECK(gearBonus(tables(), c, Effect::Might) == 3);
	c.doll[at(Slot::Body)].broken = true;
	c.doll[at(Slot::MainHand)].broken = true;
	c.doll[at(Slot::Neck)].broken = true;
	CHECK(armourClass(tables(), partyTables(), c).items == armour - tables().item("plate_armour")->armour);
	const Attack fist = meleeAttack(tables(), partyTables(), c);
	CHECK(fist.weapon == 0);
	CHECK(fist.damageMax < sword.damageMax); // the fist's 1 to 3
	CHECK(gearBonus(tables(), c, Effect::Might) == 0);
	CHECK(activeEnchantment(tables(), c.doll[at(Slot::Neck)]) == nullptr);
}

TEST_CASE("repair-skill: the difficulty by value; the power per rank, grandmaster mends anything") {
	CHECK(repairDifficulty(tables(), Item{"crude_mace"}) == 1); // 4 gold
	CHECK(repairDifficulty(tables(), Item{"sword"}) == 4); // 100
	CHECK(repairDifficulty(tables(), Item{"plate_armour"}) == 10); // 300
	CHECK(repairPower({}) == 0);
	CHECK(repairPower({4, Rank::Normal}) == 4);
	CHECK(repairPower({4, Rank::Expert}) == 8);
	CHECK(repairPower({4, Rank::Master}) == 12);
	CHECK(repairPower({1, Rank::Grandmaster}) > 1000);
	Character c = party().members[0];
	CHECK(canRepair(tables(), c, Item{"sword"}) == RepairCheck::NotBroken);
	CHECK(canRepair(tables(), c, broken("sword")) == RepairCheck::NoSkill);
	c.skills[static_cast<size_t>(Skill::Repair)] = {3, Rank::Normal};
	CHECK(canRepair(tables(), c, broken("sword")) == RepairCheck::TooHard);
	c.skills[static_cast<size_t>(Skill::Repair)] = {2, Rank::Expert};
	CHECK(canRepair(tables(), c, broken("sword")) == RepairCheck::Ok);
}

TEST_CASE("repair-skill: the party's best conscious repairer mends, or the refusal says who and what it needs") {
	Party p = party();
	Item sword = broken("sword");
	CHECK(repairByParty(tables(), partyTables(), p, sword) == "Nobody in the party has the Repair skill");
	p.members[1].skills[static_cast<size_t>(Skill::Repair)] = {2, Rank::Normal};
	p.members[2].skills[static_cast<size_t>(Skill::Repair)] = {3, Rank::Normal};
	CHECK(bestRepairer(p) == 2);
	CHECK(
		repairByParty(tables(), partyTables(), p, sword) ==
		"The Bronze sword needs Repair 4: best is " + p.members[2].name + " with 3"
	);
	CHECK(sword.broken);
	p.members[1].skills[static_cast<size_t>(Skill::Repair)] = {5, Rank::Normal};
	p.members[1].conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK(bestRepairer(p) == 2); // the unconscious one does not
	p.members[1].conditions.reset();
	CHECK(repairByParty(tables(), partyTables(), p, sword) == p.members[1].name + " mends the Bronze sword");
	CHECK_FALSE(sword.broken);
	CHECK(repairByParty(tables(), partyTables(), p, sword).empty()); // whole: nothing to say
}

TEST_CASE("repair-skill: the smith mends weapons and armour, the herb woman rings and amulets, for a share") {
	const ShopRow& smith = *shopOf(partyTables(), "tautvydas");
	const ShopRow& herbs = *shopOf(partyTables(), "zieda");
	CHECK(mends(tables(), smith, broken("sword")));
	CHECK(mends(tables(), smith, broken("leather_armour")));
	CHECK_FALSE(mends(tables(), smith, broken("ring_gem")));
	CHECK(mends(tables(), herbs, broken("ring_gem")));
	CHECK_FALSE(mends(tables(), herbs, broken("sword")));
	// 20 % of the value, less the haggle; a foreign deal dearer.
	CHECK(repairFee(tables(), smith, broken("sword"), {}) == 20);
	CHECK(repairFee(tables(), smith, broken("sword"), {10, Tongue::Shared}) == 18);
	CHECK(repairFee(tables(), smith, broken("sword"), {0, Tongue::Foreign}) == 26);
	CHECK(repairFee(tables(), smith, broken("crude_mace"), {}) == 1); // at least 1

	Party p = party();
	p.gold = 30;
	Character& c = p.members[0];
	REQUIRE(c.inventory.place(broken("sword"), 0, 0, {1, 4}));
	Trade t = repairFor(tables(), smith, p, 0, 0, 0, {});
	CHECK(t.done);
	CHECK(p.gold == 10);
	CHECK_FALSE(c.inventory.at(0, 0)->item.broken);
	t = repairFor(tables(), smith, p, 0, 0, 0, {});
	CHECK_FALSE(t.done); // not broken
	c.inventory.at(0, 0)->item.broken = true;
	t = repairFor(tables(), smith, p, 0, 0, 0, {});
	CHECK_FALSE(t.done); // 10 gold left, 20 asked
	CHECK(t.message == "Not enough gold: mending the Bronze sword costs 20");
}

TEST_CASE("repair-skill: a broken item sells for a quarter; `!` in an item cell is broken") {
	const ShopRow& smith = *shopOf(partyTables(), "tautvydas");
	const std::optional<int> whole = salePrice(tables(), smith, Item{"sword"}, {});
	const std::optional<int> cracked = salePrice(tables(), smith, broken("sword"), {});
	REQUIRE(whole);
	REQUIRE(cracked);
	CHECK(*cracked == *whole / BROKEN_SALE_DIVISOR);
	std::string error;
	const std::optional<Item> parsed = parseItem(tables(), "sword!", error);
	REQUIRE(parsed);
	CHECK(parsed->broken);
	CHECK(parsed->id == "sword");
	CHECK_FALSE(parseItem(tables(), "sword", error)->broken);
}
