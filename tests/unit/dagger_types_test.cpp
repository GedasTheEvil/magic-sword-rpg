// The daggers (plan dagger-types), on the shipped tables: the ladder, the start item, the old ids, an expert's off
// hand, the shops and the finds.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/character.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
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

std::vector<const ItemRow*> daggers() {
	std::vector<const ItemRow*> out;
	for (const ItemRow& item : T().items)
		if (item.kind == ItemKind::Melee && item.skill == Skill::Dagger)
			out.push_back(&item);
	return out;
}

bool sold(const std::string& id) {
	return std::ranges::any_of(P().shops, [&](const ShopRow& shop) {
		return std::ranges::any_of(shop.stock, [&](const auto& ware) { return ware.first == id; });
	});
}

} // namespace

TEST_CASE("dagger-types: seven daggers from +0 to +12, all one-handed, the better the dearer") {
	const std::vector<const ItemRow*> range = daggers();
	REQUIRE(range.size() == 7);
	for (size_t i = 0; i < range.size(); i++) {
		const ItemRow& item = *range[i];
		CAPTURE(item.id);
		CHECK(item.attack == static_cast<int>(2 * i));
		CHECK_FALSE(item.twoHanded);
		CHECK(item.damage == range[0]->damage);
		CHECK(item.recovery == range[0]->recovery);
		if (i > 0)
			CHECK(item.value > range[i - 1]->value);
	}
}

TEST_CASE(
	"dagger-types: the skill starts with the kitchen knife; an old save's dagger and hunting knife keep their ids"
) {
	CHECK(P().skill(Skill::Dagger).startItem == "kitchen_knife");
	CHECK(row("kitchen_knife").attack == 0);
	CHECK(row("hunting_knife").attack == 2);
	CHECK(row("hunting_knife").damage == row("kitchen_knife").damage); // 1d4, was 1d3
	CHECK(row("dagger").name == "Dagger");
	CHECK(row("dagger").attack == 4);
}

TEST_CASE("dagger-types: an expert of Dagger holds any of them in the off hand, a normal one none") {
	Character c = defaultParty(P()).members[0];
	c.skills = {};
	c.skills[static_cast<size_t>(Skill::Dagger)] = {4, Rank::Expert};
	for (const ItemRow* item : daggers())
		CHECK_MESSAGE(offHandWeapon(c, *item), item->id);
	c.skills[static_cast<size_t>(Skill::Dagger)] = {4, Rank::Normal};
	CHECK_FALSE(offHandWeapon(c, row("damask_dagger")));
}

TEST_CASE("dagger-types: the kitchen knife is never found nor sold, the damask dagger found only") {
	CHECK(treasureLevel(row("kitchen_knife")) == 0);
	CHECK(treasureLevel(row("damask_dagger")) == MAX_TREASURE_LEVEL);
	for (const char* id : {"kitchen_knife", "damask_dagger"})
		CHECK_MESSAGE(!sold(id), id);
	for (const char* id : {"hunting_knife", "dagger", "long_knife", "misericord", "rondel_dagger"})
		CHECK_MESSAGE(sold(id), id);
	MonsterRow rich;
	rich.treasurePercent = 100;
	rich.treasureLevel = MAX_TREASURE_LEVEL;
	Rng rng(7);
	std::map<std::string, int> found;
	for (int i = 0; i < 60000; i++) {
		const std::string key = rollLoot(T(), rich, rng);
		found[key.substr(0, key.find('+'))]++;
	}
	CHECK(found["damask_dagger"] > 0);
}
