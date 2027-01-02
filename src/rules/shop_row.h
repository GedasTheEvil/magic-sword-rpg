#ifndef SHOP_ROW_H
#define SHOP_ROW_H

#include "party_names.h"
#include "price_range.h"
#include "../world/rule_names.h"
#include <array>
#include <string>
#include <utility>
#include <vector>

// The rows of shops.tsv and hirelings.tsv (party_tables.h).

// A shop (plan village-shops, design.md Trade): shops.tsv's row. Its keeper (an npcs.tsv row) shows a Trade tile (its
// wares, buying, identifying) and a Buy food tile (with a fill_price) beside their topics (src/rules/shops.h).
struct ShopRow {
	std::string id;
	std::string keeper; // an npcs.tsv row
	std::vector<std::pair<std::string, int>>
		stock; // each item id it sells and how many, anew each week (restock, shops.h)
	// What it asks for a ware of its stock in place of the value's price (plan map-items: the fishermen's); rangePrice.
	std::vector<std::pair<std::string, PriceRange>> asks;
	std::array<bool, ITEM_KINDS> buys{}; // by ItemKind: the kinds it buys and identifies
	int identify = 0; // gold an item to identify; 0: it does not
	int repair = 0; // percent of an item's value to mend it (plan repair-skill); 0: it does not
	std::array<bool, ITEM_KINDS> mends{}; // by ItemKind: the kinds it mends; none listed: the kinds it buys
	int enchanted = 0; // enchanted pieces beside the stock, rolled on its worn items (plan magic-shop)
	int fillPrice = 0; // gold for the whole fill of `days` (the tavern, plan food-as-days); 0: it sells no food
	int days =
		0; // Buy food fills the party's food up to so many days (plan tavern-food-days); above 0 with a fillPrice
	int bed = 0; // gold for the party's night (plan tavern-bed); 0: no beds
	Rank rank = Rank::Normal; // a guild's highest (plan kernave-guilds): no spell above it is sold or taught
	std::string guild; // a guild's shop (plan magic-guilds): the membership (a guild award) a buyer needs; empty: none
	int line = 0;
};

// A hired helper's profession (plan hirelings, design.md Party): hirelings.tsv's row; a person's talk names it (`hire
// ID`). What they do: hirelings.h.
struct HirelingRow {
	std::string id, name; // name: "Cook"
	int fee = 0; // gold, once
	int share = 0; // percent of the gold found
	std::vector<std::pair<Skill, int>> skills; // levels added to every member's
	std::string spell; // a healing spell they cast once a day; empty: none
	SkillLevel casts; // at this
	int meals = 0, days = 0; // less food a rest, fewer days a journey on foot
	std::string text; // what they do, a sentence
	int line = 0;
};

#endif
