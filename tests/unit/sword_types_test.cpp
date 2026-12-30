// The swords (plan sword-types), on the shipped tables: the two ladders, the start item, the attack bonus on the
// damage, the hands, and how seldom the best are found.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/item.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/weapon_ranks.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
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
const ItemRow& row(const char* id) { return *T().item(id); }

std::vector<const ItemRow*> swords(bool twoHanded) {
	std::vector<const ItemRow*> out;
	for (const ItemRow& item : T().items)
		if (item.kind == ItemKind::Melee && item.skill == Skill::Sword && item.twoHanded == twoHanded)
			out.push_back(&item);
	return out;
}

// Darius, nothing worn but these, his Sword at the rank.
Character darius(Rank rank, const char* mainHand, const char* offHand = "", const char* ranged = "") {
	Character c = defaultParty(P()).members[0];
	c.doll = {};
	c.skills = {};
	c.skills[static_cast<size_t>(Skill::Sword)] = {7, rank};
	const std::pair<Slot, const char*> worn[] =
		{{Slot::MainHand, mainHand}, {Slot::OffHand, offHand}, {Slot::Ranged, ranged}};
	for (const auto& [slot, id] : worn)
		if (*id != '\0')
			c.doll[static_cast<size_t>(slot)] = foundItem(T(), id);
	return c;
}

// The lowest and the highest of many blows.
std::pair<int, int> rolled(const Character& c, Blow blow) {
	Rng rng(11);
	int lo = 1000, hi = 0;
	for (int i = 0; i < 20000; i++) {
		const int d = rollBlowDamage(T(), P(), c, blow, rng);
		lo = std::min(lo, d);
		hi = std::max(hi, d);
	}
	return {lo, hi};
}

} // namespace

TEST_CASE("sword-types: nine swords from +0 to +16, eight two-handed ones from +0 to +21, the better the dearer") {
	for (const auto& [twoHanded, count, step] : {std::tuple{false, 9, 2}, std::tuple{true, 8, 3}}) {
		const std::vector<const ItemRow*> range = swords(twoHanded);
		REQUIRE(std::ssize(range) == count);
		for (int i = 0; i < count; i++) {
			const ItemRow& item = *range[static_cast<size_t>(i)];
			CAPTURE(item.id);
			CHECK(item.attack == i * step);
			CHECK(std::ranges::contains(item.covers, Slot::OffHand) == twoHanded);
			CHECK(item.damage == range[0]->damage);
			if (i > 0)
				CHECK(item.value > range[static_cast<size_t>(i - 1)]->value);
		}
	}
}

TEST_CASE("sword-types: the skill starts with the wooden sword; an old save's sword is the bronze one") {
	CHECK(P().skill(Skill::Sword).startItem == "wooden_sword");
	CHECK(row("sword").name == "Bronze sword");
	CHECK(row("sword").attack == 4);
}

TEST_CASE("sword-types: the attack bonus counts on the damage, in the range shown and in the roll") {
	const auto both = [](const Character& c, Blow blow, int lo, int hi) {
		const Attack a = blow == Blow::Melee ? meleeAttack(T(), P(), c) : rangedAttack(T(), P(), c);
		CHECK(a.damageMin == lo + a.might);
		CHECK(a.damageMax == hi + a.might);
		CHECK(rolled(c, blow) == std::pair{a.damageMin, a.damageMax});
	};
	both(darius(Rank::Normal, "wooden_sword"), Blow::Melee, 3, 9);
	both(darius(Rank::Normal, "dukes_sword"), Blow::Melee, 3 + 16, 9 + 16);
	both(darius(Rank::Master, "steel_sword", "rusty_sword"), Blow::Melee, 6 + 8 + 2, 18 + 8 + 2); // the off hand's too
	both(darius(Rank::Normal, "", "", "composite_bow"), Blow::Shot, 2 + 2, 8 + 2);
	const Character c = darius(Rank::Normal, "dukes_sword");
	CHECK(statInfo(T(), P(), c, StatRow::Damage).contains("+16 from the weapon"));
	const Character archer = darius(Rank::Normal, "", "", "composite_bow");
	CHECK(statInfo(T(), P(), archer, StatRow::ShootDamage).contains("+2 from the weapon"));
}

TEST_CASE("sword-types: a master's off hand takes any sword but a two-handed one") {
	const Character c = darius(Rank::Master, "sword");
	for (const ItemRow* item : swords(false))
		CHECK(offHandWeapon(c, *item));
	for (const ItemRow* item : swords(true))
		CHECK_FALSE(offHandWeapon(c, *item));
}

TEST_CASE("sword-types: a two-handed sword takes off the sword and the shield") {
	const Character c = darius(Rank::Master, "sword", "round_shield");
	const int hand = static_cast<int>(Slot::MainHand), off = static_cast<int>(Slot::OffHand);
	for (const ItemRow* item : swords(true)) {
		CAPTURE(item->id);
		CHECK(inTheWay(T(), c, *item, hand) == std::vector<int>{hand, off});
	}
}

TEST_CASE("sword-types: the training swords are never found; above 700 gold the dearer the rarer") {
	MonsterRow rich;
	rich.treasurePercent = 100;
	rich.treasureLevel = MAX_TREASURE_LEVEL;
	Rng rng(5);
	std::map<std::string, int> found;
	for (int i = 0; i < 60000; i++) {
		const std::string key = rollLoot(T(), rich, rng);
		found[key.substr(0, key.find('+'))]++;
	}
	CHECK(treasureLevel(row("wooden_sword")) == 0);
	CHECK(treasureLevel(row("wooden_greatsword")) == 0);
	CHECK(found["giants_sword"] > 0);
	CHECK(found["knights_sword"] > 2 * found["dukes_sword"]); // 900 and 2500 gold
	CHECK(found["order_greatsword"] > 3 * found["giants_sword"]); // 800 and 3500
}
