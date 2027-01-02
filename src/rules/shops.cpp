#include "shops.h"
#include "knowledge.h"
#include "rest.h"
#include "../core/rng.h"
#include "../world/calendar.h"
#include "../world/tsv.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "award_row.h"
#include "party_tables.h"
#include "shop_row.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <sstream>
#include <utility>

namespace {

// `ITEM N [ITEM N]...`; none with the reason in `why`.
std::optional<std::vector<std::pair<std::string, int>>> parseStock(std::string_view text, std::string& why) {
	std::vector<std::string> words;
	std::istringstream in{std::string(text)};
	for (std::string w; in >> w;)
		words.push_back(w);
	if (words.size() % 2 != 0) {
		why = "the stock wants ITEM N pairs (dagger 4 sword 1)";
		return std::nullopt;
	}
	std::vector<std::pair<std::string, int>> stock;
	for (size_t i = 0; i + 1 < words.size(); i += 2) {
		int n = 0;
		const std::string& count = words[i + 1];
		const auto [end, ec] = std::from_chars(count.data(), count.data() + count.size(), n);
		if (ec != std::errc{} || end != count.data() + count.size() || n < 1) {
			why = "'" + count + "' is not a count of 1 or more";
			return std::nullopt;
		}
		if (!isId(words[i]) || std::ranges::contains(stock, words[i], &std::pair<std::string, int>::first)) {
			why = "'" + words[i] + "' is not an item id, or comes again";
			return std::nullopt;
		}
		stock.emplace_back(words[i], n);
	}
	return stock;
}

std::string keeperName(const Tables& tables, const ShopRow& shop) {
	const NpcRow* keeper = tables.npc(shop.keeper);
	return keeper != nullptr ? keeper->name : shop.keeper;
}

bool worn(const ItemRow* row) {
	return row != nullptr && (row->kind == ItemKind::Armour || row->kind == ItemKind::Jewellery);
}

int timesBought(const Party& party, const ShopRow& shop, std::string_view key) {
	const auto it = party.bought.find(shop.id);
	if (it == party.bought.end())
		return 0;
	const auto n = it->second.find(std::string(key));
	return n != it->second.end() ? n->second : 0;
}

bool buysKind(const ShopRow& shop, const ItemRow& row) { return shop.buys[static_cast<size_t>(row.kind)]; }

} // namespace

// Column asks: `ITEM LOWEST BASE HIGHEST`, several apart by `;`, each an item of the stock.
void readAsks(TsvReader& r, ShopRow& shop) {
	std::istringstream cell{std::string(r.cell("asks"))};
	for (std::string part; std::getline(cell, part, ';');) {
		std::istringstream words(part);
		std::string item, more;
		PriceRange p;
		if (!(words >> item >> p.lowest >> p.base >> p.highest) || words >> more)
			r.error("asks", "'" + part + "' is not ITEM LOWEST BASE HIGHEST");
		else if (p.lowest < 1 || p.lowest > p.base || p.base > p.highest)
			r.error("asks", "the prices of '" + item + "' do not go up from 1 or more");
		else if (!std::ranges::contains(shop.stock, item, &std::pair<std::string, int>::first))
			r.error("asks", "'" + item + "' is not in the stock");
		else if (std::ranges::contains(shop.asks, item, &std::pair<std::string, PriceRange>::first))
			r.error("asks", "'" + item + "' again");
		else
			shop.asks.emplace_back(item, p);
	}
}

std::vector<ShopRow> parseShops(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {
		{"id", true},
		{"keeper", true},
		{"stock"},
		{"buys"},
		{"identify"},
		{"fill_price"},
		{"days"},
		{"guild"},
		{"repair"},
		{"mends"},
		{"rank"},
		{"enchanted"},
		{"bed"},
		{"asks"}
	};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<ShopRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		ShopRow s;
		s.line = row.line;
		s.id = r.id("id");
		s.keeper = r.id("keeper");
		std::string why;
		if (const auto stock = parseStock(r.cell("stock"), why))
			s.stock = *stock;
		else
			r.error("stock", why);
		readAsks(r, s); // plan map-items
		const auto kinds = [&r](const char* column, std::array<bool, ITEM_KINDS>& out) {
			for (const std::string& kind : r.ids(column)) {
				const auto* it = std::ranges::find(ITEM_KIND_FILES, kind);
				if (it == ITEM_KIND_FILES.end())
					r.error(
						column,
						"'" + kind + "' is not an item kind (the files of items/: melee, armour, potions, ...)"
					);
				else
					out[static_cast<size_t>(it - ITEM_KIND_FILES.begin())] = true;
			}
		};
		kinds("buys", s.buys);
		kinds("mends", s.mends); // plan repair-skill
		s.repair = r.integer("repair", 0, 100, 0);
		s.enchanted = r.integer("enchanted", 0, 24, 0); // plan magic-shop
		s.identify = r.integer("identify", 0, 100'000, 0);
		s.bed = r.integer("bed", 0, 1'000, 0); // plan tavern-bed
		s.fillPrice = r.integer("fill_price", 0, 1'000, 0);
		s.days = r.integer("days", 1, 100, 0); // plan tavern-food-days
		if (r.has("days") != (s.fillPrice > 0))
			r.error("days", "a shop has both a fill price and the days its food fills up to, or neither");
		s.guild = r.id("guild");
		s.rank = static_cast<Rank>(r.choice("rank", RANK_NAMES, 0)); // plan kernave-guilds
		if (r.has("rank") && s.guild.empty())
			r.error("rank", "only a guild has a highest rank");
		if (r.rowOk() && std::ranges::contains(rows, s.id, &ShopRow::id))
			r.error("id", "'" + s.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(s));
	}
	return rows;
}

void checkShops(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
) {
	MapErrors e(tablesDir + "/shops.tsv");
	for (const ShopRow& s : partyTables.shops) {
		if (tables.npc(s.keeper) == nullptr)
			e.add(s.line, "keeper: no person '" + s.keeper + "' in npcs.tsv");
		else if (shopOf(partyTables, s.keeper) != &s)
			e.add(s.line, "keeper: '" + s.keeper + "' keeps another shop already");
		for (const auto& [id, n] : s.stock)
			if (const ItemRow* item = tables.item(id); item == nullptr)
				e.add(s.line, "stock: no item '" + id + "' in items/");
			else if (item->value < 1)
				e.add(s.line, "stock: '" + id + "' has no value: no price");
			else if (const SpellRow* spell = tables.spell(item->casts.empty() ? item->teaches : item->casts);
					 !s.guild.empty() && spell != nullptr && spell->rank > s.rank)
				e.add(s.line, "stock: '" + id + "' is above the guild's rank");
		if (s.enchanted > 0 &&
			std::ranges::none_of(s.stock, [&](const auto& ware) { return worn(tables.item(ware.first)); }))
			e.add(s.line, "enchanted: no worn item (armour, jewellery) in the stock to enchant");
		if (const AwardRow* a = partyTables.award(s.guild);
			!s.guild.empty() && (a == nullptr || a->kind != AwardKind::Guild))
			e.add(s.line, "guild: no guild award '" + s.guild + "' in awards.tsv");
	}
	errors.insert(errors.end(), e.all().begin(), e.all().end());
}

const ShopRow* shopOf(const PartyTables& tables, std::string_view npc) {
	const auto it = std::ranges::find(tables.shops, npc, &ShopRow::keeper);
	return it == tables.shops.end() ? nullptr : &*it;
}

bool trades(const ShopRow& shop) { return !shop.stock.empty() || std::ranges::contains(shop.buys, true); }

int restockWeek(double minutes) { return (GameTime{minutes}.day() - 1 + START_WEEKDAY) / WEEKDAYS; }

void restock(Party& party, const ShopRow& shop, double now) {
	int& lot = party.stockWeeks[shop.id]; // none yet, or a save from before it: the first week's
	if (const int week = restockWeek(now); lot != week) {
		party.bought.erase(shop.id);
		lot = week;
	}
}

int stockLeft(const Party& party, const ShopRow& shop, std::string_view item) {
	const auto in = std::ranges::find(shop.stock, item, &std::pair<std::string, int>::first);
	if (in == shop.stock.end())
		return 0;
	return std::max(in->second - timesBought(party, shop, item), 0);
}

std::vector<Item> enchantedStock(const Tables& tables, const ShopRow& shop, const Party& party) {
	std::vector<std::pair<const ItemRow*, const EnchantmentRow*>> pairs;
	for (const auto& [id, n] : shop.stock)
		if (const ItemRow* row = tables.item(id); worn(row))
			for (const EnchantmentRow& e : tables.enchantments)
				if (e.levelMin <= SHOP_ENCHANT_LEVEL && canCarry(*row, e))
					pairs.emplace_back(row, &e);
	std::uint64_t seed = 14695981039346656037ULL; // FNV-1a over the shop and the names: the same on every platform
	const auto mix = [&seed](std::string_view text) {
		for (const char c : text)
			seed = (seed ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
	};
	mix(shop.id);
	for (const Character& c : party.members)
		mix(c.name);
	if (const auto lot = party.stockWeeks.find(shop.id); lot != party.stockWeeks.end() && lot->second > 0)
		mix(std::to_string(lot->second)); // the first week's roll as before the restocking
	Rng rng(seed);
	std::vector<Item> stock;
	for (int i = 0; i < shop.enchanted && !pairs.empty(); i++) {
		const auto at = pairs.begin() + rng.below(static_cast<int>(pairs.size()));
		const auto [row, e] = *at;
		pairs.erase(at);
		stock.push_back(enchanted(knownItem(*row), *e, rng));
	}
	return stock;
}

int haggle(const Character& trader) { return std::min(identifyPower(trader.skill(Skill::Merchant)), MAX_HAGGLE); }

PriceTerms priceTerms(const Character& trader, Tongue tongue, int reputation) {
	const SkillLevel merchant = trader.skill(Skill::Merchant);
	return {haggle(trader), tongue, reputation, merchant.level > 0 && merchant.rank == Rank::Grandmaster};
}

int askingPrice(int gold, const PriceTerms& terms) {
	int price = std::max(gold * (100 - terms.haggle) / 100, 1);
	if (terms.tongue == Tongue::Foreign)
		price = price * (100 + FOREIGN_MARKUP) / 100;
	return std::max(price * (100 - terms.reputation) / 100, 1); // plan reputation
}

int buyPrice(const ShopRow& shop, const ItemRow& row, const PriceTerms& terms) {
	const auto own = std::ranges::find(shop.asks, row.id, &std::pair<std::string, PriceRange>::first);
	return own != shop.asks.end() ? rangePrice(own->second, terms) : askingPrice(row.value, terms);
}

std::optional<int> salePrice(const Tables& tables, const ShopRow& shop, const Item& item, const PriceTerms& terms) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr || !buysKind(shop, *row) || row->value < 1)
		return std::nullopt;
	const int share = SALE_SHARE + terms.haggle;
	// An unidentified one: the base row's sale price alone, halved; a broken one a BROKEN_SALE_DIVISOR-th of it.
	const int value = item.identified ? itemValue(tables, item) : row->value;
	const int whole = item.identified ? value * share / 100 : value * share / 200;
	int price = item.broken ? whole / BROKEN_SALE_DIVISOR : whole;
	if (terms.tongue == Tongue::Foreign)
		price = price * (100 - FOREIGN_MARKUP) / 100;
	price = price * (100 + terms.reputation) / 100; // plan reputation
	return std::clamp(price, 1, askingPrice(value, terms));
}

bool identifies(const Tables& tables, const ShopRow& shop, const Item& item) {
	const ItemRow* row = tables.item(item.id);
	return shop.identify > 0 && row != nullptr && buysKind(shop, *row);
}

bool mends(const Tables& tables, const ShopRow& shop, const Item& item) {
	const ItemRow* row = tables.item(item.id);
	if (shop.repair < 1 || row == nullptr)
		return false;
	const bool listed = std::ranges::any_of(shop.mends, [](bool k) { return k; });
	return (listed ? shop.mends : shop.buys)[static_cast<size_t>(row->kind)];
}

int repairFee(const Tables& tables, const ShopRow& shop, const Item& item, const PriceTerms& terms) {
	return askingPrice(itemValue(tables, item) * shop.repair / 100, terms);
}

std::vector<Ware> shelf(
	const Tables& tables,
	const ShopRow& shop,
	const Party& party,
	const std::function<ItemCells(const ItemRow&)>& cells
) {
	std::vector<Ware> wares;
	const auto free = [&](int page, int x, int y, ItemCells c) {
		return x + c.w <= SHELF_WIDTH && y + c.h <= SHELF_HEIGHT && std::ranges::none_of(wares, [&](const Ware& w) {
				   return w.page == page && x < w.x + w.cells.w && w.x < x + c.w && y < w.y + w.cells.h &&
						  w.y < y + c.h;
			   });
	};
	const auto lay = [&](const Item& item, int left) {
		const ItemRow* row = tables.item(item.id);
		if (row == nullptr || left < 1)
			return;
		const ItemCells c = cells(*row);
		if (c.w > SHELF_WIDTH || c.h > SHELF_HEIGHT)
			return;
		constexpr int CELLS = SHELF_WIDTH * SHELF_HEIGHT;
		for (int at = 0;; at++) // shelf by shelf, row by row from the top left, as freeCell
			if (const int page = at / CELLS, x = at % SHELF_WIDTH, y = at % CELLS / SHELF_WIDTH; free(page, x, y, c)) {
				wares.push_back({row, item, left, x, y, page, c});
				break;
			}
	};
	for (const auto& [id, n] : shop.stock)
		if (const ItemRow* row = tables.item(id))
			lay(knownItem(*row), stockLeft(party, shop, id));
	for (const Item& item : enchantedStock(tables, shop, party)) // plan magic-shop
		lay(item, 1 - timesBought(party, shop, itemKey(item)));
	return wares;
}

const Ware* wareAt(const std::vector<Ware>& wares, int x, int y) {
	const auto it = std::ranges::find_if(wares, [&](const Ware& w) {
		return x >= w.x && x < w.x + w.cells.w && y >= w.y && y < w.y + w.cells.h;
	});
	return it == wares.end() ? nullptr : &*it;
}

bool admits(const ShopRow& shop, const Party& party) {
	return shop.guild.empty() ||
		   std::ranges::any_of(party.members, [&](const Character& c) { return knows(c, shop.guild); });
}

std::string notMemberText(const PartyTables& tables, const ShopRow& shop, const Character& c) {
	const AwardRow* guild = tables.award(shop.guild);
	return std::format("{} is not a member of the {}", c.name, guild != nullptr ? guild->text : shop.guild);
}

namespace {

// One of `item` for the purse at `price` into the member's grid, counted as `key`.
Trade buyOne(
	const PartyTables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const Item& item,
	const std::string& name,
	const std::string& key,
	int left,
	int price,
	ItemCells cells
) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (!shop.guild.empty() && !knows(c, shop.guild)) // plan magic-guilds: members only
		return {false, notMemberText(tables, shop, c)};
	if (left < 1)
		return {false, "The " + name + " is sold out"};
	if (party.gold < price)
		return {false, std::format("Not enough gold: the {} costs {}", name, price)};
	const auto at = c.inventory.freeCell(cells);
	if (!at)
		return {false, std::format("No room in {}'s pack for the {}", c.name, name)};
	c.inventory.place(item, at->first, at->second, cells); // a ware is known: the keeper says what it is
	party.gold -= price;
	party.bought[shop.id][key]++;
	return {true, std::format("{} buys the {} for {} gold", c.name, name, price)};
}

} // namespace

Trade buy(
	const PartyTables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const ItemRow& item,
	ItemCells cells,
	const PriceTerms& terms
) {
	const int left = stockLeft(party, shop, item.id), price = buyPrice(shop, item, terms);
	return buyOne(tables, shop, party, member, knownItem(item), item.name, item.id, left, price, cells);
}

int warePrice(const Tables& tables, const ShopRow& shop, const Ware& ware, const PriceTerms& terms) {
	if (ware.item.enchantment.empty())
		return buyPrice(shop, *ware.row, terms);
	return askingPrice(itemValue(tables, ware.item), terms);
}

Trade buyWare(
	const PartyTables& partyTables,
	const Tables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const Ware& ware,
	const PriceTerms& terms
) {
	if (ware.item.enchantment.empty())
		return buy(partyTables, shop, party, member, *ware.row, ware.cells, terms);
	const std::string name = itemName(tables, ware.item), key = itemKey(ware.item);
	const int left = 1 - timesBought(party, shop, key), price = warePrice(tables, shop, ware, terms);
	return buyOne(partyTables, shop, party, member, ware.item, name, key, left, price, ware.cells);
}

Trade sell(const Tables& tables, const ShopRow& shop, Party& party, int member, int x, int y, const PriceTerms& terms) {
	Character& c = party.members[static_cast<size_t>(member)];
	const PlacedItem* placed = c.inventory.at(x, y);
	if (placed == nullptr)
		return {};
	const std::string name = itemName(tables, placed->item);
	const std::optional<int> price = salePrice(tables, shop, placed->item, terms);
	if (!price)
		return {false, std::format("{} does not buy the {}", keeperName(tables, shop), name)};
	c.inventory.take(x, y);
	party.gold += *price;
	return {true, std::format("{} sells the {} for {} gold", c.name, name, *price)};
}

Trade identifyFor(const Tables& tables, const ShopRow& shop, Party& party, int member, int x, int y) {
	PlacedItem* placed = party.members[static_cast<size_t>(member)].inventory.at(x, y);
	if (placed == nullptr)
		return {};
	Item& item = placed->item;
	const std::string who = keeperName(tables, shop);
	if (item.identified)
		return {false, "The " + itemName(tables, item) + " is known already"};
	if (!identifies(tables, shop, item))
		return {false, std::format("{} cannot tell what the {} is", who, itemName(tables, item))};
	if (party.gold < shop.identify)
		return {false, std::format("Not enough gold: identifying costs {}", shop.identify)};
	party.gold -= shop.identify;
	item.identified = true;
	return {true, std::format("{} identifies the {} for {} gold", who, itemName(tables, item), shop.identify)};
}

Trade repairFor(
	const Tables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	int x,
	int y,
	const PriceTerms& terms
) {
	PlacedItem* placed = party.members[static_cast<size_t>(member)].inventory.at(x, y);
	if (placed == nullptr)
		return {};
	Item& item = placed->item;
	const std::string who = keeperName(tables, shop), name = itemName(tables, item);
	if (!item.broken)
		return {false, "The " + name + " is not broken"};
	if (!mends(tables, shop, item))
		return {false, std::format("{} cannot mend the {}", who, name)};
	const int fee = repairFee(tables, shop, item, terms);
	if (party.gold < fee)
		return {false, std::format("Not enough gold: mending the {} costs {}", name, fee)};
	party.gold -= fee;
	item.broken = false;
	return {true, std::format("{} mends the {} for {} gold", who, name, fee)};
}

namespace {
std::string daysOfFood(int days) { return std::format("{} day{} of food", days, days == 1 ? "" : "s"); }
std::string coins(int n) { return std::format("{} coin{}", n, n == 1 ? "" : "s"); }
} // namespace

int daysMissing(const ShopRow& shop, const Party& party) { return std::max(shop.days - party.food, 0); }

Trade buyFood(const ShopRow& shop, Party& party) {
	const int n = daysMissing(shop, party), price = foodPrice(shop, party);
	if (n == 0)
		return {false, foodTitle(shop, party)};
	if (party.gold < price)
		return {false, std::format("Not enough gold: {} cost{} {}", daysOfFood(n), n == 1 ? "s" : "", price)};
	party.gold -= price;
	party.food += n;
	return {true, std::format("Bought {} for {}", daysOfFood(n), coins(price))};
}

Trade rentBed(const ShopRow& shop, Party& party) {
	if (shop.bed < 1)
		return {};
	if (party.gold < shop.bed)
		return {false, std::format("Not enough gold: the room costs {}", shop.bed)};
	party.gold -= shop.bed;
	rested(party);
	return {true, std::format("The party wakes rested, the room cost {} gold", shop.bed)};
}

std::string bedTitle(const ShopRow& shop) { return std::format("Rent a room for {}", shop.bed); }

int foodPrice(const ShopRow& shop, const Party& party) {
	const int n = daysMissing(shop, party);
	return n == 0 ? 0 : (shop.fillPrice * n + shop.days - 1) / shop.days; // the share of the fill, rounded up
}

std::string foodTitle(const ShopRow& shop, const Party& party) {
	const int n = daysMissing(shop, party);
	if (n == 0)
		return "You have food enough";
	return std::format("Buy {} for {}", daysOfFood(n), coins(foodPrice(shop, party)));
}
