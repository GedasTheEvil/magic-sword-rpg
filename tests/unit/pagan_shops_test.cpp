// Medvėgalis' trades and villagers (plan pagan-shops): a tavern, a trader, a smith and the Guild of Earth, whose
// membership a villager sells in her house; the walkers of the village.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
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

std::optional<Region> medvegalis() {
	std::vector<std::string> errors;
	return loadRegion(Paths::findDir(CONTENT_DIR "maps", "medvegalis"), shipped().tables, errors);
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
	const Talker talker{who, &shipped().talk.at(who->talk), s};
	return talkOptions(talker, defaultParty(shipped().party), shipped().tables, shipped().party);
}

} // namespace

TEST_CASE("pagan-shops: each house has a door and one person inside") {
	const std::optional<Region> region = medvegalis();
	REQUIRE(region.has_value());
	for (const auto& [building, person] :
		 {std::pair{"hill_tavern", "ringaile"},
		  std::pair{"trader_house", "rimtautas"},
		  std::pair{"hill_smithy", "gailius"},
		  std::pair{"hill_guild", "visvaldas"},
		  std::pair{"old_mother", "gedvyde"}}) {
		CAPTURE(building);
		CHECK(std::ranges::count(region->text.doors, building, &RegionDoor::screen) == 1);
		const std::vector<const NpcRow*> inside = shipped().tables.peopleIn(building);
		REQUIRE(inside.size() == 1);
		CHECK(inside[0]->id == person);
	}
}

TEST_CASE("pagan-shops: food at the tavern, a village's trade at the trader and the smith") {
	CHECK(std::ranges::contains(tilesOf("ringaile", &shop("ringaile")), TalkOption::Kind::Food, &TalkOption::kind));
	CHECK(shop("ringaile").bed == shop("rimgaile").bed);
	CHECK(shop("ringaile").days == 10); // the road to Kernavė (plan tavern-food-days)
	for (const char* id : {"rimtautas", "gailius"}) {
		CAPTURE(id);
		CHECK(std::ranges::contains(tilesOf(id, &shop(id)), TalkOption::Kind::Trade, &TalkOption::kind));
	}
	CHECK(sells(shop("rimtautas"), "potion_healing"));
	CHECK(sells(shop("gailius"), "spear"));
	CHECK_FALSE(sells(shop("gailius"), "plate_armour"));
	CHECK(shop("gailius").repair > 0);
}

TEST_CASE("pagan-shops: the Guild of Earth sells earth's rune stones and sticks, to members only") {
	const ShopRow& guild = shop("visvaldas");
	CHECK(guild.guild == "guild_earth");
	for (const char* id : {"rune_stone_skin", "rune_tremor", "rune_stick_stone_skin", "rune_stick_tremor"})
		CHECK(sells(guild, id));
	// A party without a member gets no Trade.
	CHECK_FALSE(std::ranges::contains(tilesOf("visvaldas", &guild), TalkOption::Kind::Trade, &TalkOption::kind));
}

TEST_CASE("pagan-shops: Gedvydė sells the membership, never a walker") {
	const NpcRow* seller = shipped().tables.npc("gedvyde");
	REQUIRE(seller != nullptr);
	CHECK(seller->building == "old_mother");
	CHECK(std::ranges::count(shipped().talk.at(seller->talk).teaches, "guild_earth", &Teaching::id) == 1);
}

TEST_CASE("pagan-shops: the village speaks Baltic, the trader the Olden tongue too") {
	for (const char* id : {"ringaile", "gailius", "visvaldas", "gedvyde", "nomeda", "kantautas", "daumantas"}) {
		CAPTURE(id);
		CHECK(shipped().tables.npc(id)->speaks == std::vector<std::string>{"baltic"});
	}
	CHECK(shipped().tables.npc("rimtautas")->speaks == std::vector<std::string>{"baltic", "olden"});
}

TEST_CASE("pagan-shops: villagers walk Medvėgalis, each with something to say") {
	const std::optional<Region> region = medvegalis();
	REQUIRE(region.has_value());
	for (const char* id : {"nomeda", "kantautas", "daumantas"}) {
		CAPTURE(id);
		CHECK(std::ranges::count(region->text.walkers, id, &PlacedWalker::id) == 1);
		CHECK(shipped().talk.at(shipped().tables.npc(id)->talk).topics.size() >= 2);
	}
}
