// The map screen (plans map-screen, cartography): the explored cells per map (marked within sight, kept after a trip
// and back), the key's gate, the screen's layout.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/map_screen.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/explored.h"
#include "../../src/world/map_state.h"
#include <optional>
#include <string>
#include <vector>

namespace {

// A flat grass region `cells` cells a side (2 m each).
Region regionOf(const std::string& name, int cells = 32) {
	Region r;
	MapErrors errors(name);
	r.text = parseRegionText(
		"region " + name + "\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\n",
		errors
	);
	REQUIRE(errors.empty());
	r.width = r.depth = cells;
	r.heights.assign(static_cast<size_t>(cells * cells), 1.f);
	r.surfaces.assign(static_cast<size_t>(cells * cells), SurfaceKind::Grass);
	return r;
}

} // namespace

TEST_CASE("map-screen: a region's cells marked within sight of the party, none beyond it") {
	const Region region = regionOf("big", 256); // 512 m
	ExploredGrid g = exploredGrid(region);
	CHECK(g.area.cells == 128); // EXPLORED_CELL_OUTDOORS
	CHECK(g.area.metres == doctest::Approx(512.f));
	CHECK(g.count() == 0);
	g.see(100.f, 100.f);
	CHECK(g.seenAt(100.f, 100.f));
	CHECK(g.seenAt(100.f + SIGHT_OUTDOORS - 3.f, 100.f));
	CHECK(g.seenAt(100.f, 100.f - SIGHT_OUTDOORS + 3.f));
	CHECK_FALSE(g.seenAt(100.f + SIGHT_OUTDOORS + 3.f, 100.f));
	CHECK_FALSE(g.seenAt(100.f + SIGHT_OUTDOORS, 100.f + SIGHT_OUTDOORS)); // a corner of the square: out of the circle
	const int near = g.count();
	g.see(100.f, 140.f); // walking south uncovers more
	CHECK(g.count() > near);
	CHECK(g.seenAt(100.f, 165.f));
	CHECK_FALSE(g.seenAt(300.f, 300.f));
	g.see(2.f, 2.f); // at the corner: nothing outside the grid
	CHECK(g.seenAt(0.5f, 0.5f));
	CHECK_FALSE(g.seenAt(-1.f, 1.f));
}

TEST_CASE("map-screen: an indoor map's grid round its sectors, its smaller sight") {
	IndoorMap map;
	Sector s;
	s.points = {{10.f, 0.f}, {30.f, 0.f}, {30.f, 10.f}, {10.f, 10.f}};
	map.sectors.push_back(s);
	ExploredGrid g = exploredGrid(map);
	CHECK(g.area.metres >= 20.f + 2.f * INDOOR_MARGIN);
	CHECK(g.area.x == doctest::Approx(20.f)); // centred on the sectors
	CHECK(g.area.z == doctest::Approx(5.f));
	CHECK(g.area.cellX(0) == doctest::Approx(10.f - INDOOR_MARGIN + EXPLORED_CELL_INDOORS / 2.f));
	g.see(12.f, 5.f);
	CHECK(g.seenAt(12.f + SIGHT_INDOORS - 1.f, 5.f));
	CHECK_FALSE(g.seenAt(12.f + SIGHT_INDOORS + 1.f, 5.f));
}

TEST_CASE("map-screen: the grids kept per map for the whole game, a trip away and back keeps them") {
	MapStates maps; // GameState::maps (plan game-state-complete)
	const Region home = regionOf("home");
	IndoorMap cave;
	Sector s;
	s.points = {{0.f, 0.f}, {8.f, 0.f}, {8.f, 8.f}, {0.f, 8.f}};
	cave.sectors.push_back(s);
	enterExplored(maps["home"], home);
	maps["home"].explored->see(20.f, 20.f);
	const int seen = exploredGrid(maps, "home")->count();
	CHECK(seen > 0);
	enterExplored(maps["cave"], cave);
	maps["cave"].explored->see(4.f, 4.f);
	CHECK(exploredGrid(maps, "cave")->count() > 0);
	CHECK(exploredGrid(maps, "home")->count() == seen); // the cave's walk marks only the cave
	enterExplored(maps["home"], home); // back: kept, not made anew
	CHECK(exploredGrid(maps, "home")->count() == seen);
	CHECK(exploredGrid(maps, "nowhere") == nullptr); // a map never entered: nothing
}

TEST_CASE("map-screen: M opens it only while a conscious member knows cartography; its Close button") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<PartyTables> t = loadPartyTables(TABLES_DIR, errors);
	REQUIRE(t.has_value());
	Party party = defaultParty(*t);
	for (Character& c : party.members)
		std::erase(c.awards, "cartography");
	CHECK_FALSE(readsMaps(party));
	CHECK(std::string(MAP_REFUSAL) == "No one can read a map");
	CHECK(grant(*t, party, 2, "cartography"));
	CHECK(readsMaps(party));
	party.members[2].conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK_FALSE(readsMaps(party));
	const MapScreenLayout l = mapScreenLayout();
	CHECK(mapScreenAt(l, l.close.cx(), l.close.cy()) == MapHit::Close);
	CHECK(mapScreenAt(l, l.map.cx(), l.map.cy()) == MapHit::None);
	for (const ui::Rect& q : {l.map, l.title, l.band, l.close}) // the party bar is never covered
		CHECK((q.y >= ui::SCREEN_BOTTOM && q.y + q.h <= ui::CANVAS_H && q.x >= 0.f && q.x + q.w <= ui::CANVAS_W));
}
