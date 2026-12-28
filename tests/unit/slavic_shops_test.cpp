// Belozersk's trades (plan slavic-shops): a market, a tavern and a smith in the izbas round the square, the church in
// the kremlin; furs, wax and honey.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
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

const ShopRow& shop(const char* keeper) {
	const ShopRow* s = shopOf(shipped().party, keeper);
	REQUIRE(s != nullptr);
	return *s;
}

bool sells(const ShopRow& s, const char* id) {
	return std::ranges::any_of(s.stock, [&](const auto& w) { return w.first == id; });
}

std::vector<TalkOption> tilesOf(const char* id, const ShopRow* s) {
	const NpcRow* who = shipped().tables.npc(id);
	REQUIRE(who != nullptr);
	Talker talker{who, &shipped().talk.at(who->talk), s};
	talker.building = shipped().tables.building(who->building);
	return talkOptions(talker, defaultParty(shipped().party), shipped().tables, shipped().party);
}

bool hasTile(const std::vector<TalkOption>& tiles, TalkOption::Kind kind) {
	return std::ranges::contains(tiles, kind, &TalkOption::kind);
}

} // namespace

TEST_CASE("slavic-shops: each house has a door in Belozersk and one person inside") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "belozersk"),
		shipped().tables,
		errors
	);
	REQUIRE(region.has_value());
	for (const auto& [building, person] :
		 {std::pair{"belozersk_market", "zavid"},
		  std::pair{"belozersk_tavern", "lyubava"},
		  std::pair{"belozersk_smithy", "kuzma"},
		  std::pair{"belozersk_church", "savva"}}) {
		CAPTURE(building);
		CHECK(std::ranges::count(region->text.doors, building, &RegionDoor::screen) == 1);
		const std::vector<const NpcRow*> inside = shipped().tables.peopleIn(building);
		REQUIRE(inside.size() == 1);
		CHECK(inside[0]->id == person);
	}
}

TEST_CASE("slavic-shops: the stores sell furs, wax and honey, the smith arms, the tavern food and a bed") {
	for (const char* good : {"sable_fur", "fox_fur", "beeswax", "honey"}) {
		CAPTURE(good);
		CHECK(sells(shop("zavid"), good));
		REQUIRE(shipped().tables.item(good) != nullptr);
	}
	CHECK(hasTile(tilesOf("zavid", &shop("zavid")), TalkOption::Kind::Trade));
	CHECK(hasTile(tilesOf("kuzma", &shop("kuzma")), TalkOption::Kind::Trade));
	CHECK(sells(shop("kuzma"), "spear"));
	CHECK_FALSE(sells(shop("kuzma"), "crossbow"));
	CHECK(shop("kuzma").repair > 0);
	CHECK(hasTile(tilesOf("lyubava", &shop("lyubava")), TalkOption::Kind::Food));
	CHECK(shop("lyubava").fillPrice > 0);
	CHECK(shop("lyubava").bed > 0);
}

TEST_CASE("slavic-shops: the church heals and takes donations like Kernavė's") {
	const BuildingRow* church = shipped().tables.building("belozersk_church");
	const BuildingRow* kernave = shipped().tables.building("town_church");
	REQUIRE(church != nullptr);
	REQUIRE(kernave != nullptr);
	CHECK(church->heal == kernave->heal);
	CHECK(church->donate == kernave->donate);
	const std::vector<TalkOption> tiles = tilesOf("savva", nullptr);
	CHECK(hasTile(tiles, TalkOption::Kind::Heal));
	CHECK(hasTile(tiles, TalkOption::Kind::Donate));
}

TEST_CASE("slavic-shops: keepers speak Slavic, the trader the Olden tongue too") {
	for (const char* id : {"lyubava", "kuzma", "savva"}) {
		CAPTURE(id);
		CHECK(shipped().tables.npc(id)->speaks == std::vector<std::string>{"slavic"});
	}
	CHECK(shipped().tables.npc("zavid")->speaks == std::vector<std::string>{"slavic", "olden"});
}
