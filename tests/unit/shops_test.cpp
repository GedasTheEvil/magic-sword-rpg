// Shops (plan village-shops): shops.tsv's rows and errors, the cross checks, prices and haggling (the Merchant skill),
// the shelf, buying (gold, room, the stock), selling (the share, an unidentified item halved, a kind not bought),
// identifying for a fee and buying food. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/shops.h"
#include "../../src/world/item_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/rules/fort.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <filesystem>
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

// The default party, empty grids, no Merchant skill, `gold` in the purse.
Party party(int gold) {
	Party p = defaultParty(partyTables());
	for (Character& c : p.members) {
		c.inventory = {};
		c.skills[static_cast<size_t>(Skill::Merchant)] = {};
	}
	p.gold = gold;
	return p;
}

const ShopRow& smith() { return *shopOf(partyTables(), "tautvydas"); }
const ItemRow& row(const char* id) { return *tables().item(id); }

const std::string HEAD = "id\tkeeper\tstock\tbuys\tidentify\tfill_price\tdays\n";

std::vector<std::string> errorsOf(const std::string& line) {
	MapErrors errors("s");
	parseShops(HEAD + line + "\n", errors);
	return errors.all();
}

} // namespace

TEST_CASE("shops.tsv: a row's stock, kinds, fee and fill price; the bad ones say why") {
	MapErrors errors("s");
	const std::vector<ShopRow> rows = parseShops(
		HEAD + "a\tzieda\tdagger 2 sword 1\tmelee armour\t20\t\nb\trimgaile\t\t\t\t3\t5\n",
		errors
	);
	REQUIRE(errors.all().empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].stock == std::vector<std::pair<std::string, int>>{{"dagger", 2}, {"sword", 1}});
	CHECK(rows[0].buys[static_cast<size_t>(ItemKind::Melee)]);
	CHECK(rows[0].buys[static_cast<size_t>(ItemKind::Armour)]);
	CHECK_FALSE(rows[0].buys[static_cast<size_t>(ItemKind::Potion)]);
	CHECK(rows[0].identify == 20);
	CHECK(rows[1].fillPrice == 3);
	CHECK(rows[1].days == 5);
	CHECK_FALSE(trades(rows[1]));
	CHECK(trades(rows[0]));

	CHECK(errorsOf("a\tzieda\tdagger\t\t\t").size() == 1); // no count
	CHECK(errorsOf("a\tzieda\tdagger 0\t\t\t").size() == 1);
	CHECK(errorsOf("a\tzieda\tdagger 1 dagger 2\t\t\t").size() == 1); // again
	CHECK(errorsOf("a\tzieda\t\tswords\t\t").size() == 1); // not a kind
	CHECK(errorsOf("a\tzieda\t\t\t\t\na\tvaidotas\t\t\t\t").size() == 1); // the id again
	CHECK(errorsOf("a\trimgaile\t\t\t\t3\t").size() == 1); // plan tavern-food-days: a fill price, no days
	CHECK(errorsOf("a\trimgaile\t\t\t\t\t5").size() == 1); // days, no fill price
}

TEST_CASE("shops: the cross checks: a keeper in npcs.tsv once, the stock's items with a value; the shipped ones pass") {
	PartyTables t = partyTables();
	t.shops = {
		ShopRow{.id = "a", .keeper = "nobody", .stock = {{"no_such_item", 1}, {"granary_key", 1}}},
		ShopRow{.id = "b", .keeper = "zieda"},
		ShopRow{.id = "c", .keeper = "zieda"}
	};
	std::vector<std::string> found;
	checkShops(t, tables(), "tables", found);
	CHECK(found.size() == 4); // the keeper, the item, the key's value, zieda again
	std::vector<std::string> shipped;
	checkShops(partyTables(), tables(), "tables", shipped);
	CHECK(shipped.empty());
	CHECK(shopOf(partyTables(), "vaidotas") == nullptr);
}

TEST_CASE("prices: a shop asks the value and pays a share of it; Merchant haggles both, up to its cap") {
	Character c;
	CHECK(haggle(c) == 0);
	CHECK(buyPrice(smith(), row("sword"), {0}) == 100);
	CHECK(buyPrice(smith(), row("chanterelle"), {0}) == 2);
	CHECK(salePrice(tables(), smith(), Item{"sword"}, {0}) == 30);
	CHECK(salePrice(tables(), smith(), Item{"crude_mace"}, {0}) == 1); // 4 x 30 %: at least 1 gold
	c.skills[static_cast<size_t>(Skill::Merchant)] = {4, Rank::Expert}; // 4 x 2
	CHECK(haggle(c) == 8);
	CHECK(priceTerms(c, Tongue::Foreign).haggle == 8); // plan talk-options: the trader's terms
	CHECK(priceTerms(c, Tongue::Foreign).tongue == Tongue::Foreign);
	CHECK(buyPrice(smith(), row("sword"), {haggle(c)}) == 92);
	CHECK(salePrice(tables(), smith(), Item{"sword"}, {haggle(c)}) == 38);
	c.skills[static_cast<size_t>(Skill::Merchant)] = {1, Rank::Grandmaster};
	CHECK(haggle(c) == MAX_HAGGLE);
	CHECK(buyPrice(smith(), row("sword"), {MAX_HAGGLE}) > *salePrice(tables(), smith(), Item{"sword"}, {MAX_HAGGLE}));
}

TEST_CASE("prices: an enchanted item sells at its value, unidentified at its base row's sale price halved") {
	Item ring = foundItem(tables(), "sword", "of_might", 3);
	const ShopRow& shop = smith();
	REQUIRE_FALSE(ring.identified);
	CHECK(salePrice(tables(), shop, ring, {0}) == 15); // 100 x 30 % / 2
	ring.identified = true;
	CHECK(salePrice(tables(), shop, ring, {0}) == itemValue(tables(), ring) * 30 / 100);
	CHECK(salePrice(tables(), shop, ring, {0}) > 30);
	CHECK_FALSE(salePrice(tables(), shop, Item{"potion_healing"}, {0})); // not the smith's kind
}

TEST_CASE("the shelf: the wares left in the stock's order, none overlapping, a sold out one gone") {
	Party p = party(0);
	const auto cells = [](const ItemRow&) { return ItemCells{2, 3}; };
	std::vector<Ware> wares = shelf(tables(), smith(), p, cells);
	REQUIRE(wares.size() == smith().stock.size()); // 20 wares of 2 x 3 on a 16 x 9 shelf: 8 x 3 places
	CHECK(wares[0].row->id == "pitchfork"); // the long ones first (plan spear-types)
	CHECK(wares[0].left == 2);
	CHECK((wares[1].x == 2 && wares[1].y == 0));
	CHECK((wares[8].x == 0 && wares[8].y == 3));
	CHECK(wareAt(wares, 3, 2) == &wares[1]);
	CHECK(wareAt(wares, 15, 8) == nullptr);
	p.bought["smith"]["pitchfork"] = 2;
	wares = shelf(tables(), smith(), p, cells);
	CHECK(wares[0].row->id == "spear");
}

TEST_CASE("buying: the gold, the selected one's grid, the stock; refused without gold, room or stock") {
	Party p = party(60);
	CHECK(buy(partyTables(), smith(), p, 1, row("dagger"), {1, 3}, priceTerms(p.members[1])).done);
	CHECK(p.gold == 20);
	CHECK(p.members[1].inventory.items().size() == 1);
	CHECK(stockLeft(p, smith(), "dagger") == 3);

	const Trade poor = buy(partyTables(), smith(), p, 1, row("sword"), {1, 3}, priceTerms(p.members[1]));
	CHECK_FALSE(poor.done);
	CHECK(poor.message == "Not enough gold: the Bronze sword costs 100");
	CHECK(p.gold == 20);

	p.gold = 1000;
	CHECK(buy(partyTables(), smith(), p, 1, row("sword"), {1, 3}, priceTerms(p.members[1])).done);
	CHECK(
		buy(partyTables(), smith(), p, 1, row("sword"), {1, 3}, priceTerms(p.members[1])).message ==
		"The Bronze sword is sold out"
	);
	const ShopRow& herbs = *shopOf(partyTables(), "zieda");
	REQUIRE(buy(partyTables(), herbs, p, 3, row("potion_antidote"), {}, priceTerms(p.members[3])).done);
	CHECK(p.members[3].inventory.items()[0].item.identified); // a ware is known, unlike one found

	Party full = party(1000);
	for (int y = 0; y < GRID_HEIGHT; y++)
		for (int x = 0; x < GRID_WIDTH; x++)
			REQUIRE(full.members[0].inventory.place(Item{"chanterelle"}, x, y, {}));
	const Trade noRoom = buy(partyTables(), smith(), full, 0, row("dagger"), {1, 3}, priceTerms(full.members[0]));
	CHECK_FALSE(noRoom.done);
	CHECK(noRoom.message == "No room in " + full.members[0].name + "'s pack for the Dagger");
	CHECK(full.gold == 1000);
	CHECK(stockLeft(full, smith(), "dagger") == 4);
}

TEST_CASE("selling: the item leaves the grid for its price; a kind the shop does not buy stays") {
	Party p = party(0);
	Character& c = p.members[2];
	REQUIRE(c.inventory.place(Item{"sword"}, 0, 0, {1, 3}));
	REQUIRE(c.inventory.place(Item{"potion_healing"}, 3, 0, {}));
	const Trade sold = sell(tables(), smith(), p, 2, 0, 2, priceTerms(p.members[2]));
	CHECK(sold.done);
	CHECK(sold.message == c.name + " sells the Bronze sword for 30 gold");
	CHECK(p.gold == 30);
	CHECK(c.inventory.at(0, 0) == nullptr);
	const Trade refused = sell(tables(), smith(), p, 2, 3, 0, priceTerms(p.members[2]));
	CHECK_FALSE(refused.done);
	CHECK(refused.message == "Tautvydas does not buy the Healing potion");
	CHECK(c.inventory.at(3, 0) != nullptr);
	CHECK(sell(tables(), smith(), p, 2, 9, 9, priceTerms(p.members[2])).message.empty()); // nothing there
}

TEST_CASE("identifying for a fee: the shop's kinds only, the gold, once") {
	Party p = party(25);
	Character& c = p.members[0];
	REQUIRE(c.inventory.place(foundItem(tables(), "sword", "of_might", 3), 0, 0, {1, 3}));
	REQUIRE(c.inventory.place(foundItem(tables(), "potion_antidote"), 2, 0, {}));
	const Trade done = identifyFor(tables(), smith(), p, 0, 0, 0);
	CHECK(done.done);
	CHECK(p.gold == 5);
	CHECK(c.inventory.at(0, 0)->item.identified);
	CHECK(identifyFor(tables(), smith(), p, 0, 0, 0).message.ends_with("is known already"));
	CHECK(identifyFor(tables(), smith(), p, 0, 2, 0).message == "Tautvydas cannot tell what the Unknown potion is");
	const ShopRow& herbs = *shopOf(partyTables(), "zieda");
	CHECK(identifyFor(tables(), herbs, p, 0, 2, 0).message == "Not enough gold: identifying costs 10");
	p.gold = 10;
	CHECK(identifyFor(tables(), herbs, p, 0, 2, 0).done);
	CHECK(p.gold == 0);
}

TEST_CASE("food-as-days: a full fill costs fill_price, a partial one its share rounded up, at least 1 coin") {
	const ShopRow& tavern = *shopOf(partyTables(), "rimgaile");
	REQUIRE(tavern.days == 7);
	REQUIRE(tavern.fillPrice == 5);
	Party p = party(100);
	p.food = 0;
	CHECK(foodTitle(tavern, p) == "Buy 7 days of food for 5 coins");
	p.food = 3; // 4 of 7 days: 2.86 coins
	CHECK(daysMissing(tavern, p) == 4);
	CHECK(foodTitle(tavern, p) == "Buy 4 days of food for 3 coins");
	const Trade bought = buyFood(tavern, p);
	CHECK(bought.done);
	CHECK(bought.message == "Bought 4 days of food for 3 coins");
	CHECK(p.food == 7);
	CHECK(p.gold == 97);
	p.food = 6;
	CHECK(foodTitle(tavern, p) == "Buy 1 day of food for 1 coin");
	CHECK(buyFood(tavern, p).message == "Bought 1 day of food for 1 coin");
	CHECK(p.gold == 96);
}

TEST_CASE("food-as-days: the shipped taverns' fill days and prices") {
	const auto check = [](const char* keeper, int days, int price) {
		CAPTURE(keeper);
		const ShopRow& s = *shopOf(partyTables(), keeper);
		CHECK(s.days == days);
		CHECK(s.fillPrice == price);
	};
	check("rimgaile", 7, 5);
	check("ringaile", 10, 7);
	check("aldona", 10, 10);
	check("kunigunde", 10, 10);
	check("lyubava", 10, 10);
}

TEST_CASE("tavern-food-days: a party with food enough buys and pays nothing, and keeps what is above the days") {
	const ShopRow& tavern = *shopOf(partyTables(), "rimgaile");
	Party p = party(100);
	for (const int food : {7, 10, 400}) { // full; ten days' at a tavern of seven; an old save's
		CAPTURE(food);
		p.food = food;
		CHECK(daysMissing(tavern, p) == 0);
		CHECK(foodPrice(tavern, p) == 0);
		CHECK(foodTitle(tavern, p) == "You have food enough");
		const Trade refused = buyFood(tavern, p);
		CHECK_FALSE(refused.done);
		CHECK(refused.message == "You have food enough");
		CHECK(p.food == food);
		CHECK(p.gold == 100);
	}
}

TEST_CASE("tavern-food-days: too little gold for the whole fill: refused, no part of it sold") {
	const ShopRow& tavern = *shopOf(partyTables(), "rimgaile");
	Party p = party(2);
	p.food = 3;
	const Trade refused = buyFood(tavern, p);
	CHECK_FALSE(refused.done);
	CHECK(refused.message == "Not enough gold: 4 days of food cost 3");
	CHECK(p.food == 3);
	CHECK(p.gold == 2);
	p.gold = 0;
	p.food = 6;
	CHECK(buyFood(tavern, p).message == "Not enough gold: 1 day of food costs 1");
	p.gold = 3;
	p.food = 3;
	CHECK(buyFood(tavern, p).done);
	CHECK(p.gold == 0);
}

TEST_CASE("food-as-days: the fill is the same whoever eats, with a cook or without") {
	const ShopRow& tavern = *shopOf(partyTables(), "rimgaile");
	Party p = party(100);
	p.food = 0;
	p.members[3].conditions.set(static_cast<size_t>(Condition::Dead));
	p.members[2].conditions.set(static_cast<size_t>(Condition::Stoned));
	p.help.meals = 1; // a cook's (hirelings.h)
	CHECK(daysMissing(tavern, p) == 7);
	CHECK(buyFood(tavern, p).done);
	CHECK(p.food == 7);
	CHECK(p.gold == 95);
}

TEST_CASE("tavern-food-days: every tavern fills up to the longest road on foot out of its region, or more") {
	int taverns = 0;
	for (const auto& entry : std::filesystem::directory_iterator(CONTENT_DIR "maps/regions")) {
		std::vector<std::string> errors;
		const std::optional<Region> region = loadRegion(entry.path().string(), tables(), errors);
		CAPTURE(entry.path().string());
		REQUIRE(region.has_value());
		const int longest = std::ranges::max(region->text.edges, {}, &RegionEdge::days).days;
		for (const ShopRow& s : partyTables().shops) {
			const std::string& building = tables().npc(s.keeper)->building;
			// A door on the map; the fort's keepers have no `building`, they are won (plan fort-buildings).
			const bool here = building.empty()
								  ? entry.path().filename() == FORT_MAP
								  : std::ranges::contains(region->text.doors, building, &RegionDoor::screen);
			if (s.fillPrice == 0 || !here)
				continue;
			CAPTURE(s.id);
			CHECK(s.days >= longest);
			taverns++;
		}
	}
	CHECK(taverns == std::ranges::count_if(partyTables().shops, [](const ShopRow& s) { return s.fillPrice > 0; }));
}

TEST_CASE("tavern-bed: a night for gold and no food; refused when the purse is short; no beds at a smithy") {
	const ShopRow& tavern = *shopOf(partyTables(), "rimgaile");
	Party p = party(9);
	p.food = 0;
	p.members[1].conditions.set(static_cast<size_t>(Condition::Weak));
	const Trade night = rentBed(tavern, p);
	CHECK(night.done);
	CHECK(night.message == "The party wakes rested, the room cost 5 gold");
	CHECK(p.gold == 4);
	CHECK(p.food == 0);
	CHECK_FALSE(p.members[1].conditions.test(static_cast<size_t>(Condition::Weak)));
	const Trade refused = rentBed(tavern, p);
	CHECK_FALSE(refused.done);
	CHECK(refused.message == "Not enough gold: the room costs 5");
	CHECK(p.gold == 4);
	CHECK_FALSE(rentBed(smith(), p).done);
}

// Plan magic-guilds: a guild's shop sells only to its members; the membership is the guild's award (bought from a
// villager as a knowledge is), the selected character's own.
TEST_CASE("magic guilds: the guild column, its cross check; a guild's shop sells to its members only") {
	MapErrors errors("s");
	const std::vector<ShopRow> rows = parseShops(
		"id\tkeeper\tstock\tbuys\tidentify\tfill_price\tguild\na\tugne\trune_torchlight 1\t\t\t\tguild_fire\n",
		errors
	);
	REQUIRE(errors.all().empty());
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].guild == "guild_fire");
	CHECK(smith().guild.empty());

	PartyTables t = partyTables();
	t.shops = {ShopRow{.id = "a", .keeper = "ugne", .guild = "cartography"}}; // a knowledge, not a guild
	std::vector<std::string> found;
	checkShops(t, tables(), "tables", found);
	REQUIRE(found.size() == 1);
	CHECK(found[0].find("guild: no guild award 'cartography'") != std::string::npos);

	const ShopRow* fire = shopOf(partyTables(), "ugne");
	const ShopRow* air = shopOf(partyTables(), "audrius");
	REQUIRE(fire != nullptr);
	REQUIRE(air != nullptr);
	CHECK(fire->guild == "guild_fire");
	CHECK(air->guild == "guild_air");

	Party p = party(500);
	CHECK(admits(smith(), p)); // play-test round 1: a guild admits a party with one of its members only
	CHECK_FALSE(admits(*fire, p));
	CHECK_FALSE(admits(*air, p));
	const Trade refused = buy(partyTables(), *fire, p, 1, row("rune_torchlight"), {}, priceTerms(p.members[1]));
	CHECK_FALSE(refused.done);
	CHECK(refused.message == p.members[1].name + " is not a member of the Guild of Fire");
	CHECK(p.gold == 500);
	CHECK(stockLeft(p, *fire, "rune_torchlight") == 3);
	REQUIRE(learn(partyTables(), p, 1, "guild_fire") == LearnCheck::Ok);
	CHECK(p.gold == 440);
	CHECK(admits(*fire, p));
	CHECK_FALSE(admits(*air, p));
	CHECK(buy(partyTables(), *fire, p, 1, row("rune_torchlight"), {}, priceTerms(p.members[1])).done);
	CHECK(p.members[1].inventory.items().size() == 1);
	CHECK_FALSE(
		buy(partyTables(), *fire, p, 0, row("rune_torchlight"), {}, priceTerms(p.members[0])).done
	); // another character is not one
	CHECK_FALSE(
		buy(partyTables(), *air, p, 1, row("rune_far_sight"), {}, priceTerms(p.members[1])).done
	); // nor of the other guild
}

TEST_CASE("prices without a shared tongue (plan languages): 30 % more to buy, 30 % less to sell, a grandmaster's too") {
	CHECK(FOREIGN_MARKUP == 30);
	CHECK(buyPrice(smith(), row("sword"), {0, Tongue::Foreign}) == 130);
	CHECK(salePrice(tables(), smith(), Item{"sword"}, {0, Tongue::Foreign}) == 21); // 30 x 0.7
	CHECK(salePrice(tables(), smith(), Item{"crude_mace"}, {0, Tongue::Foreign}) == 1); // still at least 1 gold
	// On top of the haggle: a grandmaster's 70 rises to 91, his 60 falls to 42.
	CHECK(buyPrice(smith(), row("sword"), {MAX_HAGGLE, Tongue::Foreign}) == 91);
	CHECK(salePrice(tables(), smith(), Item{"sword"}, {MAX_HAGGLE, Tongue::Foreign}) == 42);
	CHECK(buyPrice(smith(), row("sword"), {0, Tongue::Shared}) == buyPrice(smith(), row("sword"), {0}));

	Party p = party(200);
	const Trade bought =
		buy(partyTables(), smith(), p, 0, row("sword"), {1, 3}, priceTerms(p.members[0], Tongue::Foreign));
	REQUIRE(bought.done);
	CHECK(p.gold == 70);
	const auto at = p.members[0].inventory.items()[0];
	REQUIRE(sell(tables(), smith(), p, 0, at.x, at.y, priceTerms(p.members[0], Tongue::Foreign)).done);
	CHECK(p.gold == 91);
}

TEST_CASE("magic-expert-effects: what does not fit on the shelf lies on the next one") {
	const auto big = [](const ItemRow&) { return ItemCells{8, 5}; }; // two on a shelf of 16 x 9
	const std::vector<Ware> wares = shelf(tables(), smith(), Party{}, big);
	REQUIRE(wares.size() == smith().stock.size());
	for (size_t i = 0; i < wares.size(); i++) {
		CHECK(wares[i].page == static_cast<int>(i) / 2);
		CHECK(wares[i].x == static_cast<int>(i) % 2 * 8);
		CHECK(wares[i].y == 0);
	}
}
