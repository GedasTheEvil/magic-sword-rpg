// A bathhouse's steam bath (plan pirtis): health and weakness for the building's price and two hours, for nobody dead
// or stoned; its tile, also without a shared tongue; the pirtys of Kernavė and Medvėgalis, the banya of Belozersk.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/render/flame_light.h"
#include "../../src/rules/bathhouse.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

using Kind = TalkOption::Kind;

void set(Character& c, Condition condition) { c.conditions.set(static_cast<size_t>(condition)); }
bool has(const Character& c, Condition condition) { return c.conditions.test(static_cast<size_t>(condition)); }

// Four healthy members, 20 health and 5 of 10 mana each.
Party party(int gold) {
	Party p;
	p.gold = gold;
	for (Character& c : p.members) {
		c.health = c.healthMax = 20;
		c.mana = 5;
		c.manaMax = 10;
	}
	return p;
}

struct World {
	Tables tables;
	PartyTables partyTables;
	std::map<std::string, Talk> talk;
};

const World& world() {
	static const World w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> partyTables = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables.has_value());
		REQUIRE(partyTables.has_value());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return World{*tables, *partyTables, talk};
	}();
	return w;
}

// The one inside the building, on its screen.
Talker keeper(const char* building) {
	const std::vector<const NpcRow*> inside = world().tables.peopleIn(building);
	REQUIRE(inside.size() == 1);
	return {inside[0], &world().talk.at(inside[0]->talk), nullptr, world().tables.building(building)};
}

std::vector<TalkOption> options(const Talker& who, const Party& p) {
	return talkOptions(who, p, world().tables, world().partyTables);
}

TalkAct take(const TalkOption& option, const Talker& who, Party& p) {
	return act(option, who, p, world().tables, world().partyTables, 0, [](const ItemRow&) { return ItemCells{}; });
}

} // namespace

TEST_CASE("pirtis: a steam bath gives the health back and takes weakness, nothing else") {
	Party p = party(20);
	p.members[0].health = 3;
	set(p.members[0], Condition::Poisoned);
	set(p.members[1], Condition::Weak);
	set(p.members[1], Condition::Cursed);
	p.members[2].health = -2;
	set(p.members[2], Condition::Unconscious);
	CHECK(steamParty(p, 15) == SteamCheck::Ok);
	CHECK(p.gold == 5);
	for (const Character& c : p.members) {
		CHECK(c.health == 20);
		CHECK(c.mana == 5); // a rest's
	}
	CHECK(has(p.members[0], Condition::Poisoned)); // the herb woman's
	CHECK_FALSE(has(p.members[1], Condition::Weak));
	CHECK(has(p.members[1], Condition::Cursed)); // the church's
	CHECK_FALSE(has(p.members[2], Condition::Unconscious));
}

TEST_CASE("pirtis: no help for the dead and the stoned, the diseased only wake") {
	Party p = party(100);
	p.members[0].health = -30;
	set(p.members[0], Condition::Dead);
	p.members[1].health = 4;
	set(p.members[1], Condition::Stoned);
	p.members[2].health = 4;
	set(p.members[2], Condition::Diseased);
	CHECK(steamParty(p, 15) == SteamCheck::Well); // a bath would do nothing for them: no gold taken
	CHECK(p.gold == 100);

	p.members[2].health = -2;
	set(p.members[2], Condition::Unconscious);
	CHECK(steamParty(p, 15) == SteamCheck::Ok);
	CHECK(p.members[2].health == 1);
	CHECK_FALSE(has(p.members[2], Condition::Unconscious));
	CHECK(p.members[0].health == -30);
	CHECK(has(p.members[0], Condition::Dead));
	CHECK(p.members[1].health == 4);
	CHECK(has(p.members[1], Condition::Stoned));
}

TEST_CASE("pirtis: no bath for a short purse") {
	Party p = party(14);
	p.members[0].health = 3;
	CHECK(steamParty(p, 15) == SteamCheck::Gold);
	CHECK(p.gold == 14);
	CHECK(p.members[0].health == 3);
}

TEST_CASE("pirtis: the bathhouses of Kernavė, Medvėgalis and Belozersk: the tile, the gold, two hours") {
	for (const char* building : {"kernave_pirtis", "medvegalis_pirtis", "belozersk_banya"}) {
		CAPTURE(building);
		const Talker who = keeper(building);
		const int price = who.building->steam;
		REQUIRE(price > 0);
		CHECK(price < world().tables.building("herb_woman")->cure); // less than her cure, far less than a church
		CHECK(who.talk->topics.size() >= 3);

		Party p = party(price); // no Balt among them: no shared tongue is needed
		std::vector<TalkOption> tiles = options(who, p);
		REQUIRE(tiles[0].kind == Kind::Steam);
		CHECK_FALSE(tiles[0].enabled);
		CHECK(tiles[0].title == "Nobody needs a steam bath");

		set(p.members[3], Condition::Weak);
		tiles = options(who, p);
		REQUIRE(tiles[0].enabled);
		CHECK(tiles[0].icon == TalkOption::Icon::Coin);
		const TalkAct bath = take(tiles[0], who, p);
		CHECK_FALSE(bath.message.empty());
		CHECK(bath.minutes == STEAM_MINUTES); // the caller moves the clock
		CHECK(p.gold == 0);
		CHECK_FALSE(has(p.members[3], Condition::Weak));

		p.members[0].health = 1; // the purse empty: greyed, the price red
		tiles = options(who, p);
		CHECK_FALSE(tiles[0].enabled);
		CHECK(tiles[0].title.substr(tiles[0].redFrom) == std::to_string(price));
		CHECK(take(tiles[0], who, p).minutes == 0.0);
	}
	CHECK(keeper("medvegalis_pirtis").person->speaks == std::vector<std::string>{"baltic"});
}

TEST_CASE("pirtis: each town has one pirtis, smoking, its door on its screen") {
	const DecorRow* hut = world().tables.decorRow("pirtis");
	REQUIRE(hut != nullptr);
	CHECK(hut->fire == FlameKind::Smoke);
	for (const char* town : {"kernave", "medvegalis"}) {
		CAPTURE(town);
		std::vector<std::string> errors;
		const std::optional<Region> region = loadRegion(
			Paths::findDir(CONTENT_DIR "maps", town),
			world().tables,
			errors
		);
		REQUIRE(region.has_value());
		CHECK(std::ranges::count(region->text.decor, "pirtis", &PlacedDecor::id) == 1);
		CHECK(std::ranges::count(region->text.doors, std::string(town) + "_pirtis", &RegionDoor::screen) == 1);
	}
}

TEST_CASE("banya: Belozersk has the one banya, its chimney smoking without a light, its door on its screen") {
	const DecorRow* house = world().tables.decorRow("banya");
	REQUIRE(house != nullptr);
	CHECK(house->fire == FlameKind::Chimney);
	CHECK_FALSE(givesLight(house->fire));
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "belozersk"),
		world().tables,
		errors
	);
	REQUIRE(region.has_value());
	CHECK(std::ranges::count(region->text.decor, "banya", &PlacedDecor::id) == 1);
	CHECK(std::ranges::count(region->text.decor, "pirtis", &PlacedDecor::id) == 0);
	CHECK(std::ranges::count(region->text.doors, "belozersk_banya", &RegionDoor::screen) == 1);
	CHECK(keeper("belozersk_banya").person->speaks == std::vector<std::string>{"slavic"});
}
