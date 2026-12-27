// Kernavė's Germanic and Slavic districts (plan kernave-districts), on the shipped tables, talk files and region: the
// doors' screens and who is behind them, the tongues, the lessons, the shops.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/item_row.h"
#include "../../src/world/people_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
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

const NpcRow& person(const char* id) {
	const NpcRow* row = shipped().tables.npc(id);
	REQUIRE(row != nullptr);
	return *row;
}

const Talk& talkOf(const char* id) { return shipped().talk.at(person(id).talk); }

using Strings = std::vector<std::string>;

} // namespace

TEST_CASE("kernave-districts: the townsfolk speak only their district's tongue, the masters the Olden tongue too") {
	for (const char* id : {"jost", "mechtild", "wendel"})
		CHECK(person(id).speaks == Strings{"germanic"});
	for (const char* id : {"zhdan", "zlata", "radko"})
		CHECK(person(id).speaks == Strings{"slavic"});
	// Every character speaks the Olden tongue, so any party can train with Hartwig and learn from Milena.
	const Party party = defaultParty(shipped().party);
	CHECK(understands(party, person("hartwig")));
	CHECK(understands(party, person("milena")));
}

TEST_CASE("kernave-districts: Hartwig trains higher than Laumkiemis' hall, Milena teaches Germanic and Slavic") {
	CHECK(talkOf("gedgaudas").trains == 10);
	CHECK(talkOf("hartwig").trains == 20);
	Strings taught;
	for (const Teaching& t : talkOf("milena").teaches)
		if (!t.id.starts_with("guild_")) // the memberships: plan kernave-guilds
			taught.push_back(t.id);
	CHECK(taught == Strings{"germanic", "slavic"});
}

TEST_CASE("kernave-districts: the merchant and the fur trader keep shops; the fur trader sells the sable fur") {
	REQUIRE(shopOf(shipped().party, "wendel") != nullptr);
	const ShopRow* furs = shopOf(shipped().party, "radko");
	REQUIRE(furs != nullptr);
	CHECK(std::any_of(furs->stock.begin(), furs->stock.end(), [](const auto& w) { return w.first == "sable_fur"; }));
	const ItemRow* fur = shipped().tables.item("sable_fur");
	REQUIRE(fur != nullptr);
	CHECK(fur->value <= 100); // the duke's advance per lord pays for it (plan dukes-errand)
}

TEST_CASE("kernave-districts: a door for the church and each trade, the church facing the oak across the square") {
	std::vector<std::string> errors;
	const std::optional<Region> region = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "kernave"),
		shipped().tables,
		errors
	);
	CHECK(errors.empty());
	REQUIRE(region.has_value());
	for (const char* id : {"town_church", "germanic_merchant", "drill_hall", "fur_trader", "interpreter_house"}) {
		CAPTURE(id);
		const auto& doors = region->text.doors;
		CHECK(std::count_if(doors.begin(), doors.end(), [&](const auto& d) { return d.screen == id; }) == 1);
	}
	const auto placed = [&](const char* id) {
		const auto& decor = region->text.decor;
		const auto it = std::find_if(decor.begin(), decor.end(), [&](const PlacedDecor& d) { return d.id == id; });
		REQUIRE(it != decor.end());
		return *it;
	};
	CHECK(placed("wooden_church").x > 325.f); // the square: 310,310, radius 15
	CHECK(placed("altar").x < 310.f);
}
