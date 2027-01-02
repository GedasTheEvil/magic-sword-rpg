// Map items (plan map-items): food and luck used on a figure; the apple trees' season, a day's and a year's apples, the
// region line and the save; the fishermen's own prices; the horseshoe that comes back with the region's reset. On the
// shipped tables and maps.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/forage.h"
#include "../../src/rules/fruit_trees.h"
#include "../../src/rules/party_create.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/rules/shops.h"
#include "../../src/world/calendar.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/item_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <set>
#include <sstream>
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

const ItemRow& item(const char* id) { return *shipped().tables.item(id); }
int on(int day, int month, int year = START_YEAR) { return gameDayOf({day, month, year}); }

RegionText parsed(const std::string& lines, std::vector<std::string>& errors) {
	MapErrors e("m");
	RegionText text = parseRegionText("region wood\nheights h.png scale 1 base 0\nsurfaces s.png\n" + lines, e);
	checkRegionIds(text, shipped().tables, e);
	errors = e.all();
	return text;
}

// Two apple trees 20 m apart.
RegionText orchard() {
	std::vector<std::string> errors;
	RegionText text = parsed(
		"fruit_tree tree_apple apple 10 10 id a\nfruit_tree tree_apple apple 30 10 yaw 90 id b\n",
		errors
	);
	REQUIRE(errors.empty());
	return text;
}

FruitTreeState entered(const MapState& state = {}) {
	FruitTreeState trees;
	trees.enter(state, fruitTrees(orchard(), shipped().tables));
	REQUIRE(trees.trees().size() == 2);
	return trees;
}

Party party() { return defaultParty(shipped().party); }
std::string pick(FruitTreeState& trees, size_t tree, Party& p, int day) {
	return trees.pick(tree, shipped().tables, p, 0, {1, 1}, day);
}
int apples(const Party& p) {
	std::ptrdiff_t n = 0;
	for (const Character& c : p.members)
		n += std::ranges::count_if(c.inventory.items(), [](const PlacedItem& i) { return i.item.id == "apple"; });
	return static_cast<int>(n);
}

// Dropped on member 0's figure.
std::string use(Party& p, const char* id) {
	ItemPictures pictures(MEDIA_DIR);
	Rng rng(1);
	const HeldItem held{.item = Item{.id = id}, .cells = {1, 1}};
	return drop(shipped().tables, shipped().party, p, 0, held, {.on = DropOn::Doll}, pictures, rng, 0.0).text;
}

const ShopRow& shop(const char* keeper) { return *shopOf(shipped().party, keeper); }
Character buyer(SkillLevel merchant) {
	Character c = party().members[0];
	c.skills[static_cast<size_t>(Skill::Merchant)] = merchant;
	return c;
}

} // namespace

TEST_CASE("map-items: an apple and each fish is a day of food, past any tavern's fill") {
	Party p = party();
	p.food = 5;
	const std::string name = p.members[0].name;
	CHECK(use(p, "apple") == name + " eats the Apple: 6 days of food");
	for (const char* fish : {"dried_fish", "smoked_fish", "salted_fish"})
		use(p, fish);
	CHECK(p.food == 9);
	for (int i = 0; i < 20; i++)
		use(p, "apple");
	CHECK(p.food == 29);
	CHECK(apples(p) == 0); // used up
	p.members[0].conditions.set(static_cast<size_t>(Condition::Dead));
	CHECK(use(p, "apple") == name + " is dead");
	CHECK(p.food == 29);
}

TEST_CASE("map-items: the horseshoe's skill points are the user's alone; the info box says what a use does") {
	Party p = party();
	std::array<int, PARTY_SIZE> before{};
	for (size_t i = 0; i < before.size(); i++)
		before[i] = p.members[i].skillPoints;
	CHECK(use(p, "lucky_horseshoe") == p.members[0].name + " feels lucky: 2 skill points");
	CHECK(p.members[0].skillPoints == before[0] + 2);
	for (size_t i = 1; i < before.size(); i++)
		CHECK(p.members[i].skillPoints == before[i]);
	CHECK(useText(item("apple")) == "Use: 1 day of food for the party");
	CHECK(useText(item("lucky_horseshoe")) == "Use: 2 skill points for the one who uses it");
	CHECK(useText(item("whetstone")).empty());
}

TEST_CASE("map-items: apples from 15 August to 30 November, one a day, six a year") {
	CHECK(fruitStand({}, on(14, 8)) == FruitStand::None);
	CHECK(fruitStand({}, on(15, 8)) == FruitStand::Ripe);
	CHECK(fruitStand({}, on(30, 11)) == FruitStand::Ripe);
	CHECK(fruitStand({}, on(1, 12)) == FruitStand::None);
	FruitPicked tree;
	for (int k = 0; k < FRUIT_A_YEAR; k++) {
		CHECK(fruitStand(tree, on(1 + k, 9)) == FruitStand::Ripe);
		tree = pickedOnce(tree, on(1 + k, 9));
	}
	CHECK(fruitStand(pickedOnce({}, on(1, 9)), on(1, 9)) == FruitStand::Tomorrow);
	CHECK(fruitStand(tree, on(6, 9)) == FruitStand::Empty); // the sixth, the same day
	CHECK(fruitStand(tree, on(7, 9)) == FruitStand::Empty);
	CHECK(fruitStand(tree, on(7, 9, START_YEAR + 1)) == FruitStand::Ripe);
	CHECK(pickedOnce(tree, on(7, 9, START_YEAR + 1)) == FruitPicked{START_YEAR + 1, 1, on(7, 9, START_YEAR + 1)});
}

TEST_CASE("map-items: picking from a tree: what it says, each tree for itself, no room counts nothing") {
	FruitTreeState trees = entered();
	Party p = party();
	const int day = on(1, 9);
	CHECK(fruitHint(trees.trees()[0], trees.stand(0, day)) == "Apple tree: Space to pick an apple");
	CHECK(pick(trees, 0, p, day) == p.members[0].name + " picks an apple");
	CHECK(pick(trees, 0, p, day) == "Apple tree: come back tomorrow");
	CHECK(trees.shows(0, day)); // five still hang there
	CHECK(pick(trees, 1, p, day).ends_with("picks an apple"));
	CHECK(apples(p) == 2);
	for (int k = 1; k < FRUIT_A_YEAR; k++)
		pick(trees, 0, p, day + k);
	CHECK(pick(trees, 0, p, day + 6) == "Apple tree: no apples left this year");
	CHECK_FALSE(trees.shows(0, day + 6));
	CHECK(trees.shows(1, day + 6));
	CHECK_FALSE(trees.shows(1, on(1, 6)));
	CHECK(fruitHint(trees.trees()[1], trees.stand(1, on(1, 6))).empty());

	Party full = party();
	for (Character& c : full.members)
		for (int y = 0; y < GRID_HEIGHT; y++)
			for (int x = 0; x < GRID_WIDTH; x++)
				c.inventory.place(Item{"whetstone"}, x, y, {1, 1});
	CHECK(pick(trees, 1, full, day + 1) == "No room for the Apple");
	CHECK(trees.stand(1, day + 1) == FruitStand::Ripe);
}

TEST_CASE("map-items: a tree is reached from its trunk's edge, in front of the party, in the season") {
	const FruitTreeState trees = entered();
	const int day = on(1, 9);
	const float edge = trees.trees()[0].trunk;
	CHECK(edge > 0.2f);
	CHECK(trees.inReach(10.f, 10.f + FORAGE_REACH + edge - 0.01f, 0.f, day) == 0); // yaw 0 looks north
	CHECK(trees.inReach(10.f, 10.f + FORAGE_REACH + edge + 0.1f, 0.f, day) == -1);
	CHECK(trees.inReach(10.f, 12.f, 180.f, day) == -1);
	CHECK(trees.inReach(10.f, 12.f, 0.f, on(1, 6)) == -1);
	CHECK(trees.under({10.f, 1.6f, 14.f, 0.f, 0.f, -1.f}, day) == 0); // the trunk
	CHECK(trees.under({12.f, 1.6f, 14.f, 0.f, 0.f, -1.f}, day) == -1); // under the crown, past the trunk
	CHECK(trees.under({12.f, 1.6f, 14.f, 0.f, 0.6f, -0.8f}, day) == 0); // up into it
}

TEST_CASE("map-items: the fruit_tree line stands for its decor; its errors") {
	const RegionText text = orchard();
	REQUIRE(text.decor.size() == 2);
	CHECK(text.decor[1].id == "tree_apple");
	CHECK(text.decor[1].yawDeg == 90.f);
	const auto wrong = [](const std::string& line, const char* why) {
		std::vector<std::string> errors;
		parsed(line + "\n", errors);
		return std::ranges::any_of(errors, [&](const std::string& e) { return e.contains(why); });
	};
	CHECK(wrong("fruit_tree tree_apple apple 10 10", "needs an id"));
	CHECK(wrong("fruit_tree tree_oak apple 10 10 id a", "has no `fruit`"));
	CHECK(wrong("fruit_tree tree_apple pear 10 10 id a", "unknown item 'pear'"));
	CHECK(wrong("fruit_tree tree_apple apple 10 10 id a\nfruit_tree tree_apple apple 30 10 id a", "a"));
}

TEST_CASE("map-items: what was picked is the map's own") {
	FruitTreeState trees = entered();
	Party p = party();
	pick(trees, 1, p, on(1, 9));
	MapState state;
	trees.store(state);
	CHECK(state.fruit.at("b") == FruitPicked{START_YEAR, 1, on(1, 9)});
	CHECK(state.fruit.size() == 1);
	CHECK(entered(state).stand(1, on(1, 9)) == FruitStand::Tomorrow);
}

TEST_CASE("map-items: the fishermen ask their own price, on the shelf and at the purchase alike") {
	const ShopRow& fisher = shop("gaudrimas");
	const auto asks = [&](SkillLevel merchant, int reputation, Tongue tongue = Tongue::Shared) {
		return buyPrice(fisher, item("smoked_fish"), priceTerms(buyer(merchant), tongue, reputation));
	};
	const SkillLevel none{}, six{6, Rank::Normal}, grandmaster{1, Rank::Grandmaster};
	CHECK(asks(grandmaster, 0) == 15);
	CHECK(asks(grandmaster, -25, Tongue::Foreign) == 15);
	CHECK(asks(six, 15) == 20);
	CHECK(asks(none, 25) == 20);
	CHECK(asks(none, 0) == 25);
	CHECK(asks(none, -25) == 30);
	CHECK(asks(none, 25, Tongue::Foreign) == 26);
	CHECK(asks(none, 0, Tongue::Foreign) == 30); // 32.5, held at the highest

	for (const char* keeper : {"gaudrimas", "nezhdana"}) {
		const ShopRow& s = shop(keeper);
		CHECK(trades(s));
		CHECK(s.fillPrice == 0);
		Party p = party();
		p.gold = 100;
		const PriceTerms terms = priceTerms(p.members[0]);
		const std::vector<Ware> wares = shelf(shipped().tables, s, p, [](const ItemRow&) { return ItemCells{1, 1}; });
		REQUIRE(wares.size() == 2);
		for (const Ware& w : wares) {
			const int gold = p.gold;
			CHECK(buyWare(shipped().party, shipped().tables, s, p, 0, w, terms).done);
			CHECK(gold - p.gold == warePrice(shipped().tables, s, w, terms));
			CHECK(stockLeft(p, s, w.row->id) == w.left - 1); // one a purchase
		}
		CHECK_FALSE(salePrice(shipped().tables, s, Item{"dried_fish"}, terms).has_value());
	}
	// Sold on, it goes by its value.
	CHECK(*salePrice(shipped().tables, shop("saulius"), Item{"smoked_fish"}, {MAX_HAGGLE}) <= 3);
}

TEST_CASE("map-items: the region's reset lays the horseshoe down again, not a quest's item") {
	std::vector<std::string> errors;
	const RegionText text = parsed(
		"item broken_bell 60 60\nitem lucky_horseshoe 50 50 id coach_horseshoe returns\nitem lucky_horseshoe 40 40\n",
		errors
	);
	REQUIRE(errors.empty());
	MapState s;
	arrive(s, &text, 10);
	for (const ForageSpot& spot : lyingSpots(text.items, shipped().tables))
		s.picked.insert(spot.key);
	REQUIRE(s.picked.size() == 3);
	arrive(s, &text, 10 + RESET_DAYS - 1);
	CHECK(s.picked.size() == 3);
	arrive(s, &text, 10 + RESET_DAYS);
	CHECK(s.picked == std::set<std::string>{"item-broken_bell:1", "item-lucky_horseshoe:2"});
}

TEST_CASE("map-items: every region has its apple trees, every stable its four horseshoes, one by the coach") {
	for (const char* name : {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk", "vilkakalnis"}) {
		CAPTURE(name);
		std::ifstream file(Paths::findDir(CONTENT_DIR "maps", name) + "/region.map");
		std::stringstream words;
		words << file.rdbuf();
		MapErrors errors(name);
		const RegionText text = parseRegionText(words.str(), errors);
		const bool wild = std::string(name) == "vilkakalnis";
		CHECK(text.fruitTrees.size() >= (wild ? 1 : 2));
		CHECK(text.fruitTrees.size() <= (wild ? 1 : 4));
		std::vector<const LyingItem*> shoes;
		for (const LyingItem& i : text.items)
			if (i.item == "lucky_horseshoe")
				shoes.push_back(&i);
		CHECK(shoes.size() == (wild ? 0 : 4));
		const auto near = [&](const LyingItem& shoe, const char* what, float metres) {
			return std::ranges::any_of(text.decor, [&](const PlacedDecor& d) {
				return d.id.starts_with(what) && std::hypot(d.x - shoe.x, d.z - shoe.z) < metres;
			});
		};
		for (const LyingItem* shoe : shoes) {
			CHECK(shoe->returns);
			CHECK(near(*shoe, "stable", 18.f));
		}
		if (!wild)
			CHECK(std::ranges::any_of(shoes, [&](const LyingItem* shoe) { return near(*shoe, "coach", 4.f); }));
	}
}
