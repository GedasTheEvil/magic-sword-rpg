#ifndef SHOPS_H
#define SHOPS_H

#include "character.h"
#include "inventory.h"
#include "party_names.h"
#include "../world/map_lines.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Shops (plan village-shops, design.md Trade): shops.tsv's rows (ShopRow, shop_row.h), what the party bought
// (Party::bought). A shop's keeper shows a Trade tile (its wares on the shelf: a click buys one into the selected
// character's grid; that character's grid: a click sells an item, or has it identified for a fee) and, with a fill
// price, a Buy food tile (the party's food filled up to so many days). Prices by the item's value, haggled by the
// selected character's Merchant skill. GL-free; tests/unit/shops_test.cpp.

// The shelf the wares lie on: a grid of the inventory's cells (MM's shop shelves), one picture per item for sale.
constexpr int SHELF_WIDTH = 16, SHELF_HEIGHT = GRID_HEIGHT;

// shops.tsv's columns: id, keeper, stock (`ITEM N [ITEM N]...`), buys (item kinds: the files of items/, `melee
// armour`), identify (gold an item), fill_price (gold for the food's whole fill), guild (the membership a buyer needs,
// plan magic-guilds), repair (percent of an item's value to mend it) and mends (item kinds; empty: its buys; plan
// repair-skill), asks (`ITEM LOWEST BASE HIGHEST`, several apart by `;`: plan map-items). Its own errors (a bad stock,
// an unknown kind, an id again) into `errors`.
std::vector<ShopRow> parseShops(std::string_view text, MapErrors& errors);

// Column enchanted (plan magic-shop): how many enchanted pieces lie on the shelf beside the stock (enchantedStock).

// The shops against the other tables: a keeper in npcs.tsv and only one shop each, the stock's items in items/ with
// a value, a guild a guild award. Errors as `<tablesDir>/shops.tsv:4: keeper: ...`.
void checkShops(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
);

// The shop person `npc` keeps; null: none.
[[nodiscard]] const ShopRow* shopOf(const PartyTables& tables, std::string_view npc);
// Whether its Trade tile shows: it sells or buys something.
[[nodiscard]] bool trades(const ShopRow& shop);
// Shops restock (plan quest-goods-sold-out): each First Day every shop has its whole stock again and other enchanted
// pieces. The week of the clock's `minutes`, 0 the game's first.
[[nodiscard]] int restockWeek(double minutes);
// The shop's lot of the week of `now`: in a later week than the one the party last saw there, what it bought is back.
// Called before its page opens (act's Trade, talk_options.h).
void restock(Party& party, const ShopRow& shop, double now);
// How many of the item the shop has left: its stock less what the party bought of this lot (restock).
[[nodiscard]] int stockLeft(const Party& party, const ShopRow& shop, std::string_view item);

// The enchanted pieces of the shop (plan magic-shop), known, one of each, the bought ones too: `enchanted` rolls of a
// worn item (armour, jewellery) of its stock and an enchantment of a treasure level up to SHOP_ENCHANT_LEVEL it can
// carry, no pair twice. The roll hangs on the shop, the party's names and the lot's week (restock): the same all week,
// another party's another.
constexpr int SHOP_ENCHANT_LEVEL = 3;
[[nodiscard]] std::vector<Item> enchantedStock(const Tables& tables, const ShopRow& shop, const Party& party);
// Counted in Party::bought by itemKey (item.h).

// The trader's haggling, a percentage: its Merchant power (its level times its rank's factor, as identifyPower) up to
// MAX_HAGGLE; the price falls and the sale share rises by it.
constexpr int MAX_HAGGLE = 30;
constexpr int SALE_SHARE = 30; // the percentage of its value a shop pays for an item, before haggling
[[nodiscard]] int haggle(const Character& trader);
// Whether the party speaks the keeper's tongue (plan languages, understands in knowledge.h). Without it the deal is
// in the Olden tongue's basics, no haggling over it: buying costs FOREIGN_MARKUP percent more, selling brings as much
// less, on top of the Merchant skill's haggle (a grandmaster's too; the user, 2026-12-14).
enum class Tongue : std::uint8_t { Shared, Foreign };
constexpr int FOREIGN_MARKUP = 30;
// What a deal's prices hang on (plan talk-options): the trader's haggle, the tongue, the reputation with the shop's
// faction (reputationPrice, reputation.h: percent better, below 0 worse; on top of the other two); a new term is a
// field here, not a parameter of every price function.
struct PriceTerms {
	int haggle = 0;
	Tongue tongue = Tongue::Shared;
	int reputation = 0;
	bool grandmaster = false; // of Merchant: the lowest of a range (rangePrice), whatever else
};
// The terms `trader` deals on: its haggle, the tongue, the reputation's percent.
[[nodiscard]] PriceTerms priceTerms(const Character& trader, Tongue tongue = Tongue::Shared, int reputation = 0);
// A price of `gold` at the terms, as a ware's and a skill's (plan skill-teachers): less the haggle, a Foreign deal's
// FOREIGN_MARKUP more, the reputation's percent off (or on); at least 1 gold.
[[nodiscard]] int askingPrice(int gold, const PriceTerms& terms);
// What a shop asks for an item: the value less the haggle, at least 1 gold; a Foreign deal's FOREIGN_MARKUP more.
// One the shop `asks` its own price for (plan map-items): rangePrice of that.
[[nodiscard]] int buyPrice(const ShopRow& shop, const ItemRow& row, const PriceTerms& terms);
// What the shop pays for an item: SALE_SHARE plus the haggle of its value (itemValue), at least 1 gold; an
// unidentified one's base row's value alone and half that (design.md Items, MM's "sold cheap"); a Foreign deal's
// FOREIGN_MARKUP percent less; the reputation's percent more, but never above what it would ask for the item (no gold
// from buying and selling again). None: the shop does not buy its kind, or it is worth nothing.
[[nodiscard]] std::optional<int>
salePrice(const Tables& tables, const ShopRow& shop, const Item& item, const PriceTerms& terms);
// A broken item sells for a BROKEN_SALE_DIVISOR-th of its price (plan repair-skill).
constexpr int BROKEN_SALE_DIVISOR = 4;
// Whether the shop mends the item's kind (plan repair-skill): it mends (a repair share) and lists the kind in
// `mends`, or with none listed buys it. The smith mends weapons and armour, the herb woman rings and amulets.
[[nodiscard]] bool mends(const Tables& tables, const ShopRow& shop, const Item& item);
// What mending it costs: the shop's `repair` percent of its value (itemValue), less the haggle, at least 1 gold; a
// Foreign deal's FOREIGN_MARKUP more.
[[nodiscard]] int repairFee(const Tables& tables, const ShopRow& shop, const Item& item, const PriceTerms& terms);
// Whether the shop identifies the item: it identifies (a fee) and buys its kind.
[[nodiscard]] bool identifies(const Tables& tables, const ShopRow& shop, const Item& item);

// A ware on the shelf: its row and the item it is (known, its enchantment: plan magic-shop), how many are left, where
// its picture lies.
struct Ware {
	const ItemRow* row = nullptr;
	Item item;
	int left = 0;
	int x = 0, y = 0; // the top left cell on the shelf
	int page = 0; // which shelf (plan magic-expert-effects): a full one is followed by the next
	ItemCells cells;
};
// The wares left, in the stock's order, the enchanted pieces after them, each at the first free cell of the shelf
// (SHELF_WIDTH x SHELF_HEIGHT) with room, on another shelf once the first is full (Ware::page).
[[nodiscard]] std::vector<Ware> shelf(
	const Tables& tables,
	const ShopRow& shop,
	const Party& party,
	const std::function<ItemCells(const ItemRow&)>& cells
);
// The ware whose picture covers shelf cell (x, y); null: none.
[[nodiscard]] const Ware* wareAt(const std::vector<Ware>& wares, int x, int y);

// Whether the party may deal with the shop's keeper at all: a guild's (plan magic-guilds) only when a member of it is
// in the party; else its keeper says "Members only." and the party can only leave (no topics, no Learn, no Trade).
[[nodiscard]] bool admits(const ShopRow& shop, const Party& party);
// A guild's refusal to a character who is no member: "Egle is not a member of the Guild of Fire".
[[nodiscard]] std::string notMemberText(const PartyTables& tables, const ShopRow& shop, const Character& c);

// A trade's outcome: done or refused, and the message line's text either way.
struct Trade {
	bool done = false;
	std::string message;
};
// `member` buys one of the item for the purse into its own grid, identified (the keeper says what it is), at `terms`
// (its own: priceTerms(member's character, tongue)): refused when
// none is left, the gold is short or its grid has no room ("No room in Egle's pack for the Sword"); at a guild's shop
// (plan magic-guilds) also when `member` is not its member ("Egle is not a member of the Guild of Fire").
Trade buy(
	const PartyTables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const ItemRow& item,
	ItemCells cells,
	const PriceTerms& terms
);
// `member` buys the ware, plain or enchanted (plan magic-shop: its price by itemValue), as buy.
Trade buyWare(
	const PartyTables& partyTables,
	const Tables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const Ware& ware,
	const PriceTerms& terms
);
// What the shop asks for the ware: a plain one's buyPrice, an enchanted one's askingPrice of its value (itemValue).
[[nodiscard]] int warePrice(const Tables& tables, const ShopRow& shop, const Ware& ware, const PriceTerms& terms);
// `member` sells the item covering cell (x, y) of its grid at `terms` (its own): refused when the shop does not buy it.
Trade sell(const Tables& tables, const ShopRow& shop, Party& party, int member, int x, int y, const PriceTerms& terms);
// The shop identifies the item covering cell (x, y) of `member`'s grid for its fee: refused when it is known, not of
// the shop's kinds, or the gold is short.
Trade identifyFor(const Tables& tables, const ShopRow& shop, Party& party, int member, int x, int y);
// The shop mends the broken item covering cell (x, y) of `member`'s grid for repairFee at `terms` (plan
// repair-skill): refused when it is whole, not of the kinds it mends, or the gold is short.
Trade repairFor(
	const Tables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	int x,
	int y,
	const PriceTerms& terms
);
// The days the party's food is short of the shop's (plan tavern-food-days; food is days, plan food-as-days). 0: it has
// as much or more.
[[nodiscard]] int daysMissing(const ShopRow& shop, const Party& party);
// Fills the party's food up to the shop's days: daysMissing, for the purse. Refused when none is missing or the gold
// is short of them all.
Trade buyFood(const ShopRow& shop, Party& party);
// A night in the tavern's room (plan tavern-bed), for the purse: the party rested (rest.h), no food eaten. The caller
// passes the time (bedMinutes, rest.h).
Trade rentBed(const ShopRow& shop, Party& party);
// The room's tile: "Rent a room for 5".
[[nodiscard]] std::string bedTitle(const ShopRow& shop);
// What buyFood asks: the days missing's share of fill_price, rounded up.
[[nodiscard]] int foodPrice(const ShopRow& shop, const Party& party);
// The Buy food tile's title: "Buy 4 days of food for 3 coins"; "You have food enough" when none is missing.
[[nodiscard]] std::string foodTitle(const ShopRow& shop, const Party& party);

#endif
