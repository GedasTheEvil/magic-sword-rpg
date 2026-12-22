#include "shops.h"
#include "knowledge.h"
#include "rest.h"
#include "../world/tsv.h"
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

bool buysKind(const ShopRow& shop, const ItemRow& row) { return shop.buys[static_cast<size_t>(row.kind)]; }

} // namespace

std::vector<ShopRow> parseShops(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {
		{"id", true},
		{"keeper", true},
		{"stock"},
		{"buys"},
		{"identify"},
		{"meal"},
		{"guild"},
		{"repair"},
		{"mends"},
		{"rank"}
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
		s.identify = r.integer("identify", 0, 100'000, 0);
		s.meal = r.integer("meal", 0, 1'000, 0);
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

int stockLeft(const Party& party, const ShopRow& shop, std::string_view item) {
	const auto in = std::ranges::find(shop.stock, item, &std::pair<std::string, int>::first);
	if (in == shop.stock.end())
		return 0;
	int bought = 0;
	if (const auto it = party.bought.find(shop.id); it != party.bought.end())
		if (const auto n = it->second.find(std::string(item)); n != it->second.end())
			bought = n->second;
	return std::max(in->second - bought, 0);
}

int haggle(const Character& trader) { return std::min(identifyPower(trader.skill(Skill::Merchant)), MAX_HAGGLE); }

PriceTerms priceTerms(const Character& trader, Tongue tongue) { return {haggle(trader), tongue}; }

int askingPrice(int gold, const PriceTerms& terms) {
	const int price = std::max(gold * (100 - terms.haggle) / 100, 1);
	return terms.tongue == Tongue::Foreign ? price * (100 + FOREIGN_MARKUP) / 100 : price;
}

int buyPrice(const ItemRow& row, const PriceTerms& terms) { return askingPrice(row.value, terms); }

std::optional<int> salePrice(const Tables& tables, const ShopRow& shop, const Item& item, const PriceTerms& terms) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr || !buysKind(shop, *row) || row->value < 1)
		return std::nullopt;
	const int share = SALE_SHARE + terms.haggle;
	// An unidentified one: the base row's sale price alone, halved; a broken one a BROKEN_SALE_DIVISOR-th of it.
	const int whole = item.identified ? itemValue(tables, item) * share / 100 : row->value * share / 200;
	const int price = item.broken ? whole / BROKEN_SALE_DIVISOR : whole;
	return std::max(terms.tongue == Tongue::Foreign ? price * (100 - FOREIGN_MARKUP) / 100 : price, 1);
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
	const int fee = std::max(itemValue(tables, item) * shop.repair / 100 * (100 - terms.haggle) / 100, 1);
	return terms.tongue == Tongue::Foreign ? fee * (100 + FOREIGN_MARKUP) / 100 : fee;
}

std::vector<Ware> shelf(
	const Tables& tables,
	const ShopRow& shop,
	const Party& party,
	const std::function<ItemCells(const ItemRow&)>& cells
) {
	std::vector<Ware> wares;
	const auto free = [&](int x, int y, ItemCells c) {
		return x + c.w <= SHELF_WIDTH && y + c.h <= SHELF_HEIGHT && std::ranges::none_of(wares, [&](const Ware& w) {
				   return x < w.x + w.cells.w && w.x < x + c.w && y < w.y + w.cells.h && w.y < y + c.h;
			   });
	};
	for (const auto& [id, n] : shop.stock) {
		const ItemRow* row = tables.item(id);
		const int left = stockLeft(party, shop, id);
		if (row == nullptr || left < 1)
			continue;
		const ItemCells c = cells(*row);
		for (int at = 0; at < SHELF_WIDTH * SHELF_HEIGHT; at++) // row by row from the top left, as freeCell
			if (const int x = at % SHELF_WIDTH, y = at / SHELF_WIDTH; free(x, y, c)) {
				wares.push_back({row, left, x, y, c});
				break;
			}
	}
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

Trade buy(
	const PartyTables& tables,
	const ShopRow& shop,
	Party& party,
	int member,
	const ItemRow& item,
	ItemCells cells,
	const PriceTerms& terms
) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (!shop.guild.empty() && !knows(c, shop.guild)) { // plan magic-guilds: members only
		return {false, notMemberText(tables, shop, c)};
	}
	if (stockLeft(party, shop, item.id) < 1)
		return {false, "The " + item.name + " is sold out"};
	const int price = buyPrice(item, terms);
	if (party.gold < price)
		return {false, std::format("Not enough gold: the {} costs {}", item.name, price)};
	const auto at = c.inventory.freeCell(cells);
	if (!at)
		return {false, std::format("No room in {}'s pack for the {}", c.name, item.name)};
	c.inventory.place(knownItem(item), at->first, at->second, cells); // a ware is known: the keeper says what it is
	party.gold -= price;
	party.bought[shop.id][item.id]++;
	return {true, std::format("{} buys the {} for {} gold", c.name, item.name, price)};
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
int meals(const Party& party) { return std::max(restFood(party), 1); }
} // namespace

Trade buyFood(const ShopRow& shop, Party& party) {
	const int n = meals(party), price = foodPrice(shop, party);
	if (party.gold < price)
		return {false, std::format("Not enough gold: {} meals cost {}", n, price)};
	party.gold -= price;
	party.food += n;
	return {true, std::format("Bought {} meal{} for {} gold", n, n == 1 ? "" : "s", price)};
}

int foodPrice(const ShopRow& shop, const Party& party) { return meals(party) * shop.meal; }

std::string foodTitle(const ShopRow& shop, const Party& party) {
	return std::format("Buy food for {}", foodPrice(shop, party));
}
