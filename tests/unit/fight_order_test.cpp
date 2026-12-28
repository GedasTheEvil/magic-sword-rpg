// The fights of an indoor map (plan fight-sim): the `monster` lines grouped by sector and by the way between them, in
// the order of the way from the entrance and not of the map file; their names; doors opened; the ones without a way.
#include "../../external/doctest/doctest.h"
#include "../../src/world/fight_order.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/monster_row.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

namespace {

// Three rooms in a row, corridors between them, and one apart that no way leads to:
// a (0..8), c (20..28), d (40..48); island (60..68).
const std::string ROOMS = "indoor rooms\ntextures floor_slabs ceiling_rough wall_stone\nentrance in 1 0 4\n"
						  "sector a floor 0 ceil 3 poly 0,0 8,0 8,2 8,4 8,8 0,8\n"
						  "sector ac floor 0 ceil 3 poly 8,2 20,2 20,4 8,4\n"
						  "sector c floor 0 ceil 3 poly 20,0 28,0 28,2 28,4 28,8 20,8 20,4 20,2\n"
						  "sector cd floor 0 ceil 3 poly 28,2 40,2 40,4 28,4\n"
						  "sector d floor 0 ceil 3 poly 40,0 48,0 48,8 40,8 40,4 40,2\n"
						  "sector island floor 0 ceil 3 poly 60,0 68,0 68,8 60,8\n";

Tables tables() {
	Tables t;
	for (const auto& [id, temper] :
		 {std::pair{"wolf", Temper::Hostile}, {"bat", Temper::Territorial}, {"hen", Temper::Timid}}) {
		MonsterRow row;
		row.id = id;
		row.temper = temper;
		t.monsters.push_back(row);
	}
	return t;
}

IndoorMap rooms(const std::string& more) {

	MapErrors errors("rooms");
	return parseIndoorText(ROOMS + more, errors);
}

std::vector<FightGroup> order(const IndoorMap& map) { return fightOrder(map, tables(), WalkGrid(map, {}), {1.f, 4.f}); }

std::vector<std::string> names(const std::vector<FightGroup>& fights) {
	std::vector<std::string> out;
	for (const FightGroup& f : fights)
		out.push_back(f.name);
	return out;
}

using Names = std::vector<std::string>;

} // namespace

TEST_CASE(
	"Fight order: by the way from the entrance; a sector's lines are one fight, named by their ids or the sector"
) {
	const std::vector<FightGroup> fights = order(rooms(
		"monster wolf 47 0 1 count 3 id den_wolves\n"
		"monster bat 24 0 6\n"
		"monster bat 41 0 7 id den_bats\n"
		"monster wolf 6 0 4 count 2 id mouth\n"
		"monster hen 3 0 3\n"
	));
	CHECK(names(fights) == Names{"mouth", "c", "den"});
	CHECK(fights[0].count == 2);
	CHECK(fights[0].walk == doctest::Approx(5.f).epsilon(0.1));
	CHECK(fights[2].count == 4);
	CHECK(fights[2].has("den_wolves#2"));
	CHECK_FALSE(fights[2].has("den_wolves_too#0"));
	CHECK_FALSE(fights[0].has("den_wolves#2"));
	CHECK(fights[1].has("bat:1#0")); // a line without an id
}

TEST_CASE("Fight order: lines of two sectors are one fight when near on foot, two when far or through a wall") {
	CHECK(names(order(rooms("monster wolf 6 0 3 id guard\nmonster wolf 11 0 3 id guard_way\n"))) == Names{"guard"});
	CHECK(
		names(order(rooms("monster wolf 2 0 3 id guard\nmonster wolf 18 0 3 id guard_way\n"))) ==
		Names{"guard", "guard_way"}
	);
}

TEST_CASE("Fight order: a shut door is no way until openDoors; a room apart has none, and comes last") {
	IndoorMap map = rooms(
		"mover ac ceil 0 3 speed 1 trigger use\nmonster wolf 64 0 4 id lost\nmonster wolf 24 0 4 id behind\n"
	);
	map.sectors[1].ceiling.height = 0.f; // shut, as the movers set it
	CHECK_FALSE(order(map)[0].reached);
	openDoors(map);
	const std::vector<FightGroup> fights = order(map);
	CHECK(names(fights) == Names{"behind", "lost"});
	CHECK(fights[0].reached);
	CHECK_FALSE(fights[1].reached);
}

TEST_CASE("Fight order: named fights, by name or the beginning of the ids, joined by +") {
	const std::vector<FightGroup> all = order(rooms(
		"monster wolf 6 0 4 id mouth\nmonster wolf 24 0 4 count 2 id hall\nmonster wolf 47 0 1 id den\n"
		"monster bat 41 0 7 id leader\n"
	));
	CHECK(names(all) == Names{"mouth", "hall", "leader"});
	std::string why;
	const auto named = namedFights(all, {"den", "hall+mouth"}, why);
	REQUIRE(named);
	CHECK(names(*named) == Names{"den", "hall+mouth"});
	CHECK((*named)[0].count == 1);
	CHECK((*named)[1].count == 3);
	CHECK((*named)[1].has("mouth#0"));
	CHECK_FALSE(namedFights(all, {"hall", "cellar"}, why));
	CHECK(why == "no fight 'cellar' on this map; there are: mouth hall leader");
	CHECK_FALSE(namedFights(all, {"hall+"}, why));
}
