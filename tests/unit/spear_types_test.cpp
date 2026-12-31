// The spears (plan spear-types), on the shipped tables: the ladder, the start item, the old ids, a master's shield, the
// shelves and the finds.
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

TEST_CASE(
	"spear-types: ten spears from +0 to +18 by 2, all two-handed, the better the dearer; the Leitis spear on top"
) {
	const std::vector<const ItemRow*> spears = range(Skill::Spear);
	REQUIRE(spears.size() == 10);
	for (size_t i = 0; i < spears.size(); i++) {
		const ItemRow& item = *spears[i];
		CAPTURE(item.id);
		CHECK(item.attack == 2 * static_cast<int>(i));
		CHECK(item.twoHanded);
		if (i + 1 < spears.size()) {
			CHECK(item.damage == spears[0]->damage);
			CHECK(item.recovery == spears[0]->recovery);
		}
		if (i > 0)
			CHECK(item.value > spears[i - 1]->value);
	}
	CHECK(spears[0]->id == "flint_spear");
	CHECK(spears[9]->id == "leitis_spear");
	CHECK(row("leitis_spear").damage == Dice{2, 10, 0});
	CHECK(row("leitis_spear").rank == Rank::Master);
}

TEST_CASE("spear-types: the skill starts with the flint spear; an old save's spear and Leitis spear keep their ids") {
	CHECK(P().skill(Skill::Spear).startItem == "flint_spear");
	CHECK(row("flint_spear").attack == 0);
	CHECK(row("flint_spear").damage == row("spear").damage);
	CHECK(row("spear").attack == 4);
	CHECK(row("leitis_spear").attack == 18);
}

TEST_CASE("spear-types: below master a spear takes off the shield; a master keeps it beside a fork or a trident") {
	Character c = defaultParty(P()).members[0];
	c.doll = {};
	c.skills = {};
	c.skills[static_cast<size_t>(Skill::Spear)] = {7, Rank::Expert};
	c.doll[static_cast<size_t>(Slot::OffHand)] = foundItem(T(), "round_shield");
	const int hand = static_cast<int>(Slot::MainHand), off = static_cast<int>(Slot::OffHand);
	for (const char* id : {"pitchfork", "fishing_trident", "war_fork", "winged_spear"}) {
		CAPTURE(id);
		CHECK(inTheWay(T(), c, row(id), hand) == std::vector<int>{off});
	}
	c.skills[static_cast<size_t>(Skill::Spear)].rank = Rank::Master;
	for (const ItemRow* item : range(Skill::Spear)) {
		CAPTURE(item->id);
		CHECK(inTheWay(T(), c, *item, hand).empty());
		CHECK(equip(T(), c, Item{item->id}, hand) == EquipCheck::Ok);
		CHECK(c.doll[static_cast<size_t>(Slot::OffHand)].id == "round_shield");
		c.doll[static_cast<size_t>(Slot::MainHand)] = {};
	}
}

TEST_CASE(
	"spear-types: the village shelves still one page, the towns' two; the flint and the Leitis spear never found, the "
	"winged one found only"
) {
	fits({{"tautvydas", 1}, {"gailius", 1}, {"fort_smith", 1}, {"kestas", 2}, {"kuzma", 2}, {"wendel", 2}});
	for (const char* id : {"flint_spear", "leitis_spear"})
		CHECK_MESSAGE(treasureLevel(row(id)) == 0, id);
	for (const char* id : {"flint_spear", "winged_spear", "leitis_spear"})
		CHECK_MESSAGE(!sold(id), id);
	for (const char* id :
		 {"pitchfork", "spear", "boar_spear", "fishing_trident", "steel_spear", "knights_lance", "war_fork"})
		CHECK_MESSAGE(sold(id), id);
	CHECK(richFinds()["winged_spear"] > 0);
}
