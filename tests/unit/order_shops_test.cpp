// Ritterburg's church and trades (plan order-shops), on the shipped tables, talk files and map: the doors, the keepers'
// tongues, the spell books, the armour, the crossbows and who teaches them.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/inventory.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/skill_teachers.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <utility>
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

bool sells(const ShopRow& s, const std::string& id) {
	return std::ranges::any_of(s.stock, [&](const auto& w) { return w.first == id; });
}

std::vector<Skill> teaches(const char* id) {
	const NpcRow* who = shipped().tables.npc(id);
	REQUIRE(who != nullptr);
	return skillsTaught(shipped().tables, &shipped().talk.at(who->talk), shopOf(shipped().party, id));
}

using Strings = std::vector<std::string>;

} // namespace

TEST_CASE("order-shops: the church and each shop have a door and one person inside") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "ritterburg"),
		shipped().tables,
		errors
	);
	REQUIRE(region.has_value());
	for (const auto& [building, person] :
		 {std::pair{"brick_church", "gerold"},
		  std::pair{"scriptorium", "ambrosius"},
		  std::pair{"crossed_keys", "kunigunde"},
		  std::pair{"merchant_store", "dieter"},
		  std::pair{"armoury", "reinhold"}}) {
		CAPTURE(building);
		CHECK(std::ranges::count(region->text.doors, building, &RegionDoor::screen) == 1);
		const std::vector<const NpcRow*> inside = shipped().tables.peopleIn(building);
		REQUIRE(inside.size() == 1);
		CHECK(inside[0]->id == person);
	}
	const BuildingRow* church = shipped().tables.building("brick_church");
	REQUIRE(church != nullptr);
	CHECK(church->heal > 0);
	CHECK(church->donate > 0);
}

TEST_CASE("order-shops: they speak Germanic, the traders the Olden tongue too") {
	CHECK(shipped().tables.npc("gerold")->speaks == Strings{"germanic", "latin"});
	for (const char* id : {"ambrosius", "kunigunde", "dieter", "reinhold"}) {
		CAPTURE(id);
		CHECK(shipped().tables.npc(id)->speaks == Strings{"germanic", "olden"});
	}
}

TEST_CASE("order-shops: every spell of the elemental and self schools as a book, all on the shelves") {
	const ShopRow& books = shop("ambrosius");
	CHECK(books.guild.empty());
	size_t n = 0;
	for (const SpellRow& spell : shipped().tables.spells) {
		if (spell.school == Skill::Light || spell.school == Skill::Dark || spell.id == "soften_stone" ||
			spell.id == "clear_mind")
			continue; // plan magic-master-teachers: nothing turns to stone or insane yet
		CAPTURE(spell.id);
		CHECK(sells(books, "book_" + spell.id));
		n++;
	}
	// Plan magic-master-self: and the scrolls of Call Back, Cure Disease and Shared Bread.
	CHECK(books.stock.size() == n + 3);
	const auto cells = [](const ItemRow&) { return ItemCells{2, 2}; };
	CHECK(shelf(shipped().tables, books, defaultParty(shipped().party), cells).size() == n + 3);
}

TEST_CASE("order-shops: the best armour on any shelf, and crossbows sold and taught here alone") {
	const ShopRow& armourer = shop("reinhold");
	CHECK(sells(armourer, "knights_plate"));
	CHECK(sells(armourer, "crossbow"));
	CHECK(sells(armourer, "steel_crossbow"));
	CHECK(std::ranges::contains(teaches("reinhold"), Skill::Crossbow));
	CHECK(std::ranges::contains(teaches("reinhold"), Skill::HeavyArmour));
	for (const ShopRow& s : shipped().party.shops) {
		if (s.keeper == "reinhold")
			continue;
		CAPTURE(s.keeper);
		CHECK_FALSE(sells(s, "crossbow"));
		CHECK_FALSE(sells(s, "steel_crossbow"));
		CHECK_FALSE(sells(s, "knights_plate"));
	}
	for (const NpcRow& who : shipped().tables.npcs) {
		if (who.id == "reinhold")
			continue;
		CAPTURE(who.id);
		CHECK_FALSE(std::ranges::contains(teaches(who.id.c_str()), Skill::Crossbow));
	}
}

TEST_CASE("order-shops: food and a bed at the inn, trade at the other three") {
	CHECK(shop("kunigunde").fillPrice > 0);
	CHECK(shop("kunigunde").bed > 0);
	for (const char* id : {"ambrosius", "dieter", "reinhold"}) {
		CAPTURE(id);
		const NpcRow* who = shipped().tables.npc(id);
		const Talker talker{who, &shipped().talk.at(who->talk), &shop(id)};
		CHECK(
			std::ranges::contains(
				talkOptions(talker, defaultParty(shipped().party), shipped().tables, shipped().party),
				TalkOption::Kind::Trade,
				&TalkOption::kind
			)
		);
	}
}
