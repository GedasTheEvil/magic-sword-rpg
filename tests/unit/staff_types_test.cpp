// The staves (plan staff-types), on the shipped tables: the ladder, the start item, the old id, the hands, the shelves
// and the finds.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/core/rng.h"
#include "../../src/rules/character.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/inventory.h"
#include "../../src/rules/item.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/weapon_ranks.h"
#include "../../src/world/item_row.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <string>
#include <tuple>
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

std::vector<const ItemRow*> range(Skill skill) {
	std::vector<const ItemRow*> out;
	for (const ItemRow& item : T().items)
		if (item.kind == ItemKind::Melee && item.skill == skill)
			out.push_back(&item);
	return out;
}

bool sold(const std::string& id) {
	return std::ranges::any_of(P().shops, [&](const ShopRow& shop) {
		return std::ranges::any_of(shop.stock, [&](const auto& ware) { return ware.first == id; });
	});
}

std::map<std::string, int> richFinds() {
	MonsterRow rich;
	rich.treasurePercent = 100;
	rich.treasureLevel = MAX_TREASURE_LEVEL;
	Rng rng(9);
	std::map<std::string, int> found;
	for (int i = 0; i < 60000; i++) {
		const std::string key = rollLoot(T(), rich, rng);
		found[key.substr(0, key.find('+'))]++;
	}
	return found;
}

// Each keeper's shelf in so many pages (the towns' smiths had two already).
void fits(std::initializer_list<std::pair<const char*, int>> keepers) {
	const auto cells = [](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); };
	for (const auto& [keeper, pages] : keepers) {
		const std::string who = keeper;
		CAPTURE(who);
		const std::vector<Ware> wares = shelf(T(), *shopOf(P(), keeper), Party{}, cells);
		CHECK(std::ranges::all_of(wares, [&](const Ware& w) { return w.page < pages; }));
	}
}

} // namespace

TEST_CASE("staff-types: six staves from +0 to +13, all two-handed, 2d4, the better the dearer") {
	const std::vector<const ItemRow*> staves = range(Skill::Staff);
	REQUIRE(staves.size() == 6);
	const int ladder[] = {0, 3, 5, 8, 10, 13};
	for (size_t i = 0; i < staves.size(); i++) {
		const ItemRow& item = *staves[i];
		CAPTURE(item.id);
		CHECK(item.attack == ladder[i]);
		CHECK(item.twoHanded);
		CHECK(item.damage == staves[0]->damage);
		CHECK(item.recovery == staves[0]->recovery);
		if (i > 0)
			CHECK(item.value > staves[i - 1]->value);
	}
	CHECK(staves[0]->id == "hazel_branch");
	CHECK(staves[5]->id == "amber_staff");
}

TEST_CASE("staff-types: the skill starts with the hazel branch; an old save's staff is the iron-shod one at +3") {
	CHECK(P().skill(Skill::Staff).startItem == "hazel_branch");
	CHECK(row("hazel_branch").attack == 0);
	CHECK(row("hazel_branch").damage == row("staff").damage);
	CHECK(row("staff").name == "Staff");
	CHECK(row("staff").attack == 3);
}

TEST_CASE("staff-types: every staff takes off the weapon and the shield, even a grandmaster's") {
	Character c = defaultParty(P()).members[0];
	c.doll = {};
	c.skills = {};
	c.skills[static_cast<size_t>(Skill::Staff)] = {10, Rank::Grandmaster};
	c.doll[static_cast<size_t>(Slot::MainHand)] = foundItem(T(), "dagger");
	c.doll[static_cast<size_t>(Slot::OffHand)] = foundItem(T(), "round_shield");
	const int hand = static_cast<int>(Slot::MainHand), off = static_cast<int>(Slot::OffHand);
	for (const ItemRow* item : range(Skill::Staff)) {
		CAPTURE(item->id);
		CHECK(inTheWay(T(), c, *item, hand) == std::vector<int>{hand, off});
	}
}

TEST_CASE(
	"staff-types: the village shelves still one page, the towns' two; the branch never found, the amber staff found "
	"only"
) {
	fits({{"tautvydas", 1}, {"gailius", 1}, {"kestas", 2}, {"wendel", 2}});
	CHECK(treasureLevel(row("hazel_branch")) == 0);
	for (const char* id : {"hazel_branch", "amber_staff"})
		CHECK_MESSAGE(!sold(id), id);
	for (const char* id : {"staff", "pilgrims_staff", "ironbound_staff", "krivule"})
		CHECK_MESSAGE(sold(id), id);
	CHECK(richFinds()["amber_staff"] > 0);
}
