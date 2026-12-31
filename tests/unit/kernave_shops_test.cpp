// Kernavė's everyday trades and Baltic townsfolk (plan kernave-shops): an inn, a market house and a smithy, a town's
// stock beside Laumkiemis', and the walkers of the Baltic district.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/item_row.h"
#include "../../src/world/people_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

std::optional<Region> kernave() {
	std::vector<std::string> errors;
	return loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), shipped().tables, errors);
}

const ShopRow& shop(const char* keeper) {
	const ShopRow* s = shopOf(shipped().party, keeper);
	REQUIRE(s != nullptr);
	return *s;
}

int stockValue(const ShopRow& s) {
	int sum = 0;
	for (const auto& [id, n] : s.stock)
		sum += shipped().tables.item(id)->value * n;
	return sum;
}

} // namespace

TEST_CASE("kernave-shops: the inn, the market house and the smithy each have a door and one keeper") {
	const std::optional<Region> region = kernave();
	REQUIRE(region.has_value());
	for (const auto& [building, keeper] :
		 {std::pair{"town_inn", "aldona"}, std::pair{"town_market", "saulius"}, std::pair{"town_smithy", "kestas"}}) {
		CAPTURE(building);
		CHECK(std::ranges::count(region->text.doors, building, &RegionDoor::screen) == 1);
		const std::vector<const NpcRow*> inside = shipped().tables.peopleIn(building);
		REQUIRE(inside.size() == 1);
		CHECK(inside[0]->id == keeper);
		const Talker who{inside[0], &shipped().talk.at(inside[0]->talk), &shop(keeper)};
		const std::vector<TalkOption> tiles =
			talkOptions(who, defaultParty(shipped().party), shipped().tables, shipped().party);
		const bool food = std::ranges::contains(tiles, TalkOption::Kind::Food, &TalkOption::kind);
		CHECK(food == (std::string(building) == "town_inn"));
		CHECK(std::ranges::contains(tiles, TalkOption::Kind::Trade, &TalkOption::kind) != food);
	}
}

TEST_CASE("kernave-shops: a town's shelves, more and a step better than Laumkiemis'") {
	CHECK(shop("aldona").fillPrice > shop("rimgaile").fillPrice);
	CHECK(shop("aldona").bed > shop("rimgaile").bed); // plan tavern-bed
	const ShopRow& town = shop("kestas");
	const ShopRow& village = shop("tautvydas");
	CHECK(stockValue(town) > 2 * stockValue(village));
	// Everything the village smith forges but the hunting knife, which the market house sells, and the cheapest swords
	// and axes, the pitchfork and the fishing trident (plans sword-types, axe-types, spear-types), which a town's smith
	// does not touch.
	for (const auto& [id, n] : village.stock) {
		if (id == "rusty_sword" || id == "wooden_greatsword" || id == "rusty_greatsword" || id == "carpenters_axe" ||
			id == "felling_axe" || id == "pitchfork" || id == "fishing_trident")
			continue;
		CAPTURE(id);
		const auto has = [&](const ShopRow& s) {
			return std::ranges::any_of(s.stock, [&](const auto& w) { return w.first == id; });
		};
		CHECK((has(town) || has(shop("saulius"))));
	}
	for (const char* id : {"composite_bow", "plate_armour"})
		CHECK(std::ranges::any_of(town.stock, [&](const auto& w) { return w.first == id; }));
	const ShopRow& market = shop("saulius");
	CHECK(std::ranges::any_of(market.stock, [](const auto& w) { return w.first == "potion_mana"; }));
	CHECK(market.identify > 0);
}

TEST_CASE("kernave-shops: Baltic townsfolk walk the district, each with something to say") {
	const std::optional<Region> region = kernave();
	REQUIRE(region.has_value());
	for (const char* id : {"ramune", "tauras", "jurate"}) {
		CAPTURE(id);
		CHECK(std::ranges::count(region->text.walkers, id, &PlacedWalker::id) == 1);
		const NpcRow* who = shipped().tables.npc(id);
		REQUIRE(who != nullptr);
		CHECK(who->speaks == std::vector<std::string>{"baltic"});
		CHECK(shipped().talk.at(who->talk).topics.size() >= 2);
	}
}
