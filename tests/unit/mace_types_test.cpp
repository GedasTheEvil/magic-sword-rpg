// The maces (plan mace-types), on the shipped tables: the ladder, one-handed all, the start item, the old ids, the
// shops and the finds.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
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

bool sold(const std::string& id) {
	return std::ranges::any_of(P().shops, [&](const ShopRow& shop) {
		return std::ranges::any_of(shop.stock, [&](const auto& ware) { return ware.first == id; });
	});
}

} // namespace

TEST_CASE("mace-types: nine maces from +0 to +16, all one-handed, the better the dearer") {
	std::vector<const ItemRow*> range;
	for (const ItemRow& item : T().items)
		if (item.kind == ItemKind::Melee && item.skill == Skill::Mace)
			range.push_back(&item);
	REQUIRE(range.size() == 9);
	for (size_t i = 0; i < range.size(); i++) {
		const ItemRow& item = *range[i];
		CAPTURE(item.id);
		CHECK(item.attack == static_cast<int>(2 * i));
		CHECK_FALSE(item.twoHanded);
		CHECK_FALSE(std::ranges::contains(item.covers, Slot::OffHand));
		CHECK(item.damage == range[0]->damage);
		if (i > 0)
			CHECK(item.value > range[i - 1]->value);
	}
}

TEST_CASE("mace-types: the skill starts with the crude mace; an old save's mace and club keep their ids") {
	CHECK(P().skill(Skill::Mace).startItem == "crude_mace");
	CHECK(row("crude_mace").attack == 0);
	CHECK(row("club").attack == 2);
	CHECK(row("mace").name == "Iron mace");
	CHECK(row("mace").attack == 4);
	CHECK(row("mace").damage == row("crude_mace").damage); // 1d6: the bonus is the damage now
}

TEST_CASE("mace-types: the crude mace is never found nor sold; the best two are found only") {
	CHECK(treasureLevel(row("crude_mace")) == 0);
	for (const char* id : {"crude_mace", "knights_mace", "bulava"})
		CHECK_MESSAGE(!sold(id), id);
	for (const char* id : {"club", "mace", "war_hammer", "flail", "morning_star", "buzdygan"})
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
	CHECK(found["bulava"] > 0);
	CHECK(found["buzdygan"] > 2 * found["bulava"]); // 850 and 2300 gold
}
