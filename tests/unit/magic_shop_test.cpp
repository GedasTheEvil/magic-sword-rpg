// The magic shop (plan magic-shop): its stock by kind, the enchanted pieces rolled beside it, their prices, buying one.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/alchemy.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/shops.h"
#include "../../src/world/game_time.h"
#include "../../src/world/item_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct World {
	Tables tables;
	PartyTables party;
};

const World& world() {
	static const World w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return World{*tables, *party};
	}();
	return w;
}

const Tables& T() { return world().tables; }
const ShopRow& charms() { return *shopOf(world().party, "skaiste"); }

Party party(int gold) {
	Party p = defaultParty(world().party);
	for (Character& c : p.members) {
		c.inventory = {};
		c.skills[static_cast<size_t>(Skill::Merchant)] = {};
	}
	p.gold = gold;
	return p;
}

ItemCells one(const ItemRow&) { return {}; }

std::vector<Ware> enchantedWares(const Party& p) {
	std::vector<Ware> wares = shelf(T(), charms(), p, one);
	std::erase_if(wares, [](const Ware& w) { return w.item.enchantment.empty(); });
	return wares;
}

} // namespace

TEST_CASE(
	"magic-shop: open to all; one-time spells in both faiths' form and small worn items, two master potions, no lessons"
) {
	CHECK(charms().guild.empty());
	int scrolls = 0, sticks = 0, potions = 0;
	for (const auto& [id, n] : charms().stock) {
		CAPTURE(id);
		const ItemRow& row = *T().item(id);
		CHECK(row.teaches.empty());
		if (row.kind == ItemKind::Potion) { // plan alchemy-master: a master's, the Herbalist's last lot
			CHECK(mixTier(T(), id) == Rank::Master);
			potions++;
			continue;
		}
		CHECK((row.kind == ItemKind::Scroll || row.kind == ItemKind::Jewellery || row.kind == ItemKind::Armour));
		if (row.kind == ItemKind::Armour)
			CHECK(row.skill == Skill::None); // boots, belts, gloves, cloaks: no armour, no shield
		if (row.kind == ItemKind::Scroll)
			(row.script == Script::Runes ? sticks : scrolls)++;
	}
	CHECK(potions >= 2); // two different ones
	CHECK(scrolls >= 6);
	CHECK(sticks >= 6);
	for (const char* id : {"ring_band", "amulet", "leather_belt", "leather_boots", "leather_gloves", "wool_cloak"})
		CHECK(stockLeft(party(0), charms(), id) > 0);
}

TEST_CASE("magic-shop: the enchanted pieces: known, one of each, the same all week, another party's differ") {
	const Party p = party(0);
	const std::vector<Item> stock = enchantedStock(T(), charms(), p);
	REQUIRE(stock.size() == static_cast<size_t>(charms().enchanted));
	std::map<std::string, int> seen;
	for (const Item& item : stock) {
		CAPTURE(itemKey(item));
		CHECK(item.identified);
		const EnchantmentRow& e = *T().enchantment(item.enchantment);
		CHECK(canCarry(*T().item(item.id), e));
		CHECK(e.levelMin <= SHOP_ENCHANT_LEVEL);
		CHECK(item.amount >= e.amount.min());
		CHECK(item.amount <= e.amount.max());
		CHECK(++seen[item.id + item.enchantment] == 1);
		std::string error;
		CHECK(parseItem(T(), itemKey(item), error)->amount == item.amount);
	}
	CHECK(enchantedStock(T(), charms(), p) == stock);
	bool differs = false; // some of ten other parties' shelves
	for (int i = 0; i < 10; i++) {
		Party other = p;
		other.members[0].name = "Other" + std::to_string(i);
		differs = differs || enchantedStock(T(), charms(), other) != stock;
	}
	CHECK(differs);
	CHECK(enchantedStock(T(), *shopOf(world().party, "tautvydas"), p).empty()); // the smith's column is empty
}

TEST_CASE("quest-goods-sold-out: the next week's enchanted pieces are others, a bought one's place filled") {
	Party p = party(5000);
	const std::vector<Item> first = enchantedStock(T(), charms(), p);
	restock(p, charms(), 0.0);
	CHECK(enchantedStock(T(), charms(), p) == first);
	REQUIRE(buyWare(world().party, T(), charms(), p, 1, enchantedWares(p).front(), {}).done);
	restock(p, charms(), 7.0 * MINUTES_PER_DAY);
	CHECK(enchantedStock(T(), charms(), p) != first);
	CHECK(enchantedWares(p).size() == static_cast<size_t>(charms().enchanted));
}

TEST_CASE("magic-shop: an enchanted piece costs its enchanted value, is bought once and stays gone") {
	Party p = party(5000);
	const std::vector<Ware> wares = enchantedWares(p);
	REQUIRE(wares.size() == static_cast<size_t>(charms().enchanted));
	const Ware ware = wares.front();
	const PriceTerms terms = priceTerms(p.members[1]);
	const int price = warePrice(T(), charms(), ware, terms);
	CHECK(price == itemValue(T(), ware.item));
	CHECK(price > ware.row->value);
	Party poor = party(price - 1);
	CHECK_FALSE(buyWare(world().party, T(), charms(), poor, 1, ware, terms).done);
	CHECK(poor.bought.empty());
	const Trade done = buyWare(world().party, T(), charms(), p, 1, ware, terms);
	CHECK(done.done);
	CHECK(done.message.find(itemName(T(), ware.item)) != std::string::npos);
	CHECK(p.gold == 5000 - price);
	REQUIRE(p.members[1].inventory.items().size() == 1);
	CHECK(p.members[1].inventory.items()[0].item == ware.item);
	CHECK(enchantedWares(p).size() == wares.size() - 1);
	CHECK_FALSE(buyWare(world().party, T(), charms(), p, 1, ware, terms).done);
	CHECK(stockLeft(p, charms(), ware.item.id) == stockLeft(party(0), charms(), ware.item.id)); // the plain ones stay
}

TEST_CASE("magic-shop: the shipped shelf has room for every ware; `enchanted` without a worn item is an error") {
	ItemPictures pictures{MEDIA_DIR};
	const auto cells = [&](const ItemRow& row) { return pictures.cells(row); };
	CHECK(
		shelf(T(), charms(), party(0), cells).size() == charms().stock.size() + static_cast<size_t>(charms().enchanted)
	);
	PartyTables bad = world().party;
	bad.shops = {charms()};
	bad.shops[0].stock = {{"scroll_heal", 1}};
	std::vector<std::string> errors;
	checkShops(bad, T(), "t", errors);
	REQUIRE(errors.size() == 1);
	CHECK(errors[0].find("enchanted: no worn item") != std::string::npos);
}
