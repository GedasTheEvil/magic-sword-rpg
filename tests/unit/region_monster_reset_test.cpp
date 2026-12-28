// A region's monsters and plants come back every two years from the first visit (plan region-monster-reset): when the
// reset is due, what it brings back and what it leaves, the `once` lines (the save: save_game_test.cpp).
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/forage.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quests.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/map_state.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/monsters.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <set>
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

// Two rats and a bear that stays dead, chanterelles, a bell that lies there; the second rat line after a `once` one of
// the same row, so that its key counts it.
RegionText wood() {
	MapErrors errors("m");
	RegionText text = parseRegionText(
		"region wood\nheights h.png scale 1 base 0\nsurfaces s.png\n"
		"monster rat 10 10 count 2 radius 2\nmonster rat 30 30 once\nmonster rat 50 50 id den\n"
		"monster bear_old 70 70 id bear once\n"
		"forage chanterelle 20 20 count 3 radius 2\nforage bilberry 40 40 id patch\n"
		"item broken_bell 60 60\n",
		errors
	);
	for (const std::string& e : errors.all())
		FAIL(e);
	return text;
}

// First visited on `day`, everything there killed or taken.
MapState emptied(int day) {
	MapState s;
	arrive(s, nullptr, day);
	for (const char* key :
		 {"rat:1#0", "rat:1#1", "rat:2#0", "den#0", "bear#0", "walker:villager:1", "walker:skomantas:1"})
		s.kills[key] = {.x = 1.f, .looted = false, .item = "sword"};
	s.wasting["rat:1#1"] = {2, 10.f};
	s.picked = {"chanterelle:1#0", "chanterelle:1#2", "patch#0", "item-broken_bell:1#0"};
	s.provoked = true;
	s.chests["nook"] = {.gold = 5, .items = {{"dagger"}}};
	s.traps["chest:nook"] = {true, true};
	s.plots["a"] = {"smith", "vaidotas", 12, false};
	return s;
}

bool ratsBack(const MapState& s) { return !s.kills.contains("rat:1#0"); }

} // namespace

TEST_CASE("region-monster-reset: due when a two years' period from the first visit has ended since the last one") {
	CHECK_FALSE(resetDue(10, 10, 10));
	CHECK_FALSE(resetDue(10, 10, 10 + 729));
	CHECK(resetDue(10, 10, 10 + 730));
	CHECK(resetDue(10, 10, 10 + 3 * 730)); // some periods missed
	CHECK(resetDue(10, 10 + 700, 10 + 730)); // a visit in between does not move the periods
	CHECK_FALSE(resetDue(10, 10 + 730, 10 + 1459));
	CHECK(resetDue(10, 10 + 1000, 10 + 1460));
}

TEST_CASE("region-monster-reset: monsters and plants come back; villagers, chests and what is once stay") {
	const RegionText text = wood();
	MapState s = emptied(5);
	arrive(s, &text, 5 + 729);
	CHECK(s.kills.size() == 7);
	CHECK(s.wasting.size() == 1);
	CHECK(s.picked.size() == 4);
	CHECK(s.lastVisit == 5 + 729);

	arrive(s, &text, 5 + 730);
	std::vector<std::string> dead;
	for (const auto& [key, d] : s.kills)
		dead.push_back(key);
	CHECK(dead == std::vector<std::string>{"bear#0", "rat:2#0", "walker:skomantas:1", "walker:villager:1"});
	CHECK(s.wasting.empty());
	CHECK(s.picked == std::set<std::string>{"item-broken_bell:1#0"});
	CHECK(s.provoked);
	CHECK(s.chests.at("nook") == ChestLeft{.gold = 5, .items = {{"dagger"}}});
	CHECK(s.traps.at("chest:nook").spent);
	CHECK(s.plots.contains("a"));
	CHECK(s.firstVisit == 5);
}

TEST_CASE("region-monster-reset: periods missed bring one reset, a kill after it lasts to the next period") {
	const RegionText text = wood();
	MapState s = emptied(1);
	arrive(s, &text, 1 + 2 * 730 + 100);
	CHECK(ratsBack(s));
	s.kills["rat:1#0"] = {};
	arrive(s, &text, 1 + 3 * 730 - 1);
	CHECK_FALSE(ratsBack(s));
	arrive(s, &text, 1 + 3 * 730);
	CHECK(ratsBack(s));
}

TEST_CASE("region-monster-reset: an indoor map is never reset") {
	MapState s = emptied(1);
	arrive(s, nullptr, 5000);
	CHECK(s.kills.size() == 7);
	CHECK(s.picked.size() == 4);
}

TEST_CASE("region-monster-reset: the keys are those the forage spots and the monsters have") {
	const Tables& tables = shipped().tables;
	const RegionText text = wood();
	MapState s;
	arrive(s, &text, 1);
	for (const ForageSpot& spot : forageSpots(text, tables))
		s.picked.insert(spot.key);
	CHECK(s.picked.size() == 4);
	const std::vector<ForageSpot> bell = lyingSpots(text.items, tables);
	REQUIRE(bell.size() == 1);
	s.picked.insert(bell[0].key);
	Region region;
	region.width = region.depth = 64;
	region.heights.assign(64 * 64, 0.f);
	region.surfaces.assign(64 * 64, SurfaceKind::Grass);
	region.text = text;
	Tables rows = tables;
	MonsterRow rat = *tables.monster("rat_giant");
	rat.id = "rat";
	std::erase_if(rows.monsters, [](const MonsterRow& r) { return r.id == "rat"; });
	rows.monsters.push_back(rat);
	const Monsters monsters(MonsterGround(region), rows, {}, 1);
	for (const Monster& m : monsters.all)
		s.kills[m.key] = {};
	REQUIRE(s.kills.size() == 5);
	arrive(s, &text, 731);
	CHECK(s.kills.size() == 2); // the two `once` lines'
	CHECK(s.picked == std::set<std::string>{bell[0].key});
}

TEST_CASE("region-monster-reset: a monster line ends in once, in a region only") {
	const RegionText text = wood();
	CHECK_FALSE(text.monsters[0].once);
	CHECK(text.monsters[1].once);
	CHECK(text.monsters[3].once);
	CHECK(text.monsters[3].key == "bear");
	const auto read = [](std::vector<std::string> words, bool indoors, MapErrors& errors) {
		return readPlacedMonster({.number = 3, .words = std::move(words)}, indoors, errors);
	};
	MapErrors errors("m");
	CHECK_FALSE(read({"monster", "rat", "1", "0", "1", "once"}, true, errors));
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("m:3: once is for a region") == 0);
	CHECK_FALSE(read({"monster", "rat", "1", "1", "once", "count", "2"}, false, errors)); // not the last word
	CHECK(errors.all().size() == 2);
}

TEST_CASE("region-monster-reset: Vilkakalnis' holders and Belozersk's old bear stay dead, its animals come back") {
	std::vector<std::string> errors;
	const auto hill = loadRegion("content/maps/regions/vilkakalnis", shipped().tables, errors);
	const auto town = loadRegion("content/maps/regions/belozersk", shipped().tables, errors);
	REQUIRE(hill);
	REQUIRE(town);
	int held = 0;
	for (const PlacedMonster& m : hill->text.monsters) {
		CAPTURE(m.line);
		const bool holds = m.key.starts_with("village_") || m.key.starts_with("fort_") || m.key.starts_with("mine_");
		CHECK(m.once == holds);
		held += holds ? 1 : 0;
	}
	CHECK(held == 24);
	for (const PlacedMonster& m : town->text.monsters) {
		CAPTURE(m.line);
		CHECK(m.once == (m.id == "bear_old"));
	}
}

TEST_CASE("region-monster-reset: a kill goal once met stays met, one not met waits for the monsters again") {
	const PartyTables& t = shipped().party;
	Party party = defaultParty(t);
	party.quests["granary_rats"].given = true;
	const auto cleared = [](bool all) {
		return [all](const std::vector<std::string>&, const std::string&) { return all; };
	};
	markKills(t, party, "pagirys", cleared(false));
	CHECK_FALSE(party.quests.at("granary_rats").met);
	markKills(t, party, "pagirys", cleared(true));
	CHECK(party.quests.at("granary_rats").met);
	markKills(t, party, "pagirys", cleared(false)); // the rats are back
	CHECK(party.quests.at("granary_rats").met);
}
