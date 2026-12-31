// The axes (plan axe-types), on the shipped tables: the two ladders, the start item, the old id, the hands, the smiths'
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

std::vector<const ItemRow*> axes(bool twoHanded) {
	std::vector<const ItemRow*> out;
	for (const ItemRow& item : T().items)
		if (item.kind == ItemKind::Melee && item.skill == Skill::Axe && item.twoHanded == twoHanded)
			out.push_back(&item);
	return out;
}

bool sold(const std::string& id) {
	return std::ranges::any_of(P().shops, [&](const ShopRow& shop) {
		return std::ranges::any_of(shop.stock, [&](const auto& ware) { return ware.first == id; });
	});
}

} // namespace

TEST_CASE("axe-types: nine axes from +0 to +16, eight two-handed ones from +0 to +21, the better the dearer") {
	for (const auto& [twoHanded, count, step] : {std::tuple{false, 9, 2}, std::tuple{true, 8, 3}}) {
		const std::vector<const ItemRow*> range = axes(twoHanded);
		REQUIRE(std::ssize(range) == count);
		for (int i = 0; i < count; i++) {
			const ItemRow& item = *range[static_cast<size_t>(i)];
			CAPTURE(item.id);
			CHECK(item.attack == i * step);
			CHECK(std::ranges::contains(item.covers, Slot::OffHand) == twoHanded);
			CHECK(item.damage == range[0]->damage);
			CHECK(item.recovery == range[0]->recovery);
			if (i > 0)
				CHECK(item.value > range[static_cast<size_t>(i - 1)]->value);
		}
	}
	CHECK(row("halberd").twoHanded);
	CHECK(row("poleaxe").skill == Skill::Axe);
}

TEST_CASE("axe-types: the skill starts with the rusty wood axe; an old save's axe is the bearded one") {
	CHECK(P().skill(Skill::Axe).startItem == "rusty_axe");
	CHECK(row("rusty_axe").attack == 0);
	CHECK(row("rusty_axe").damage == row("axe").damage);
	CHECK(row("axe").name == "Bearded axe");
	CHECK(row("axe").attack == 4);
}

TEST_CASE("axe-types: a two-handed axe takes off the axe and the shield") {
	Character c = defaultParty(P()).members[0];
	c.doll = {};
	c.skills = {};
	c.skills[static_cast<size_t>(Skill::Axe)] = {7, Rank::Master};
	c.doll[static_cast<size_t>(Slot::MainHand)] = foundItem(T(), "axe");
	c.doll[static_cast<size_t>(Slot::OffHand)] = foundItem(T(), "round_shield");
	const int hand = static_cast<int>(Slot::MainHand), off = static_cast<int>(Slot::OffHand);
	for (const ItemRow* item : axes(true)) {
		CAPTURE(item->id);
		CHECK(inTheWay(T(), c, *item, hand) == std::vector<int>{hand, off});
	}
}

TEST_CASE(
	"axe-types: the village smiths' shelves still one page, the towns' two; the start axes never found, the best "
	"found only"
) {
	const auto cells = [](const ItemRow& item) { return itemCellsOf(item, MEDIA_DIR); };
	for (const auto& [keeper, pages] :
		 {std::pair{"tautvydas", 1}, {"gailius", 1}, {"fort_smith", 1}, {"kestas", 2}, {"kuzma", 2}}) {
		CAPTURE(keeper);
		const std::vector<Ware> wares = shelf(T(), *shopOf(P(), keeper), Party{}, cells);
		CHECK(std::ranges::all_of(wares, [&](const Ware& w) { return w.page < pages; }));
	}
	for (const char* id : {"rusty_axe", "felling_axe"})
		CHECK_MESSAGE(treasureLevel(row(id)) == 0, id);
	for (const char* id :
		 {"rusty_axe",
		  "semigallian_axe",
		  "boyars_axe",
		  "voivodes_axe",
		  "order_halberd",
		  "princes_poleaxe",
		  "oak_feller"})
		CHECK_MESSAGE(!sold(id), id);
	for (const char* id :
		 {"carpenters_axe",
		  "axe",
		  "iron_axe",
		  "steel_axe",
		  "riders_axe",
		  "felling_axe",
		  "long_axe",
		  "bardiche",
		  "halberd",
		  "poleaxe"})
		CHECK_MESSAGE(sold(id), id);
	MonsterRow rich;
	rich.treasurePercent = 100;
	rich.treasureLevel = MAX_TREASURE_LEVEL;
	Rng rng(9);
	std::map<std::string, int> found;
	for (int i = 0; i < 60000; i++) {
		const std::string key = rollLoot(T(), rich, rng);
		found[key.substr(0, key.find('+'))]++;
	}
	CHECK(found["oak_feller"] > 0);
	CHECK(found["voivodes_axe"] > 0);
}
