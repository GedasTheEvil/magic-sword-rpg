// The map screen (plans map-screen, cartography): the explored cells per map (marked within sight, kept after a trip
// and back), the regions visited placed by their edges on the world map, the party's mark there, the key's gate.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/map_screen.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/explored.h"
#include <optional>
#include <string>
#include <vector>

namespace {

// A flat grass region `cells` cells a side (2 m each), its edges' lines added.
Region regionOf(const std::string& name, const std::string& lines = "", int cells = 32) {
	Region r;
	MapErrors errors(name);
	r.text = parseRegionText(
		"region " + name + "\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\n" + lines,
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
	const Region region = regionOf("big", "", 256); // 512 m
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
	MapMemory memory;
	const Region home = regionOf("home", "edge north up 1\n");
	IndoorMap cave;
	Sector s;
	s.points = {{0.f, 0.f}, {8.f, 0.f}, {8.f, 8.f}, {0.f, 8.f}};
	cave.sectors.push_back(s);
	memory.enter("home", home);
	memory.see("home", 20.f, 20.f, 90.f);
	const int seen = memory.grid("home")->count();
	CHECK(seen > 0);
	CHECK(memory.region == "home");
	memory.enter("cave", cave);
	memory.see("cave", 4.f, 4.f, 0.f);
	CHECK(memory.grid("cave")->count() > 0);
	CHECK(memory.region == "home"); // the world map's mark stays at the last place outdoors
	CHECK(memory.x == doctest::Approx(20.f));
	CHECK(memory.yawDeg == doctest::Approx(90.f));
	memory.enter("home", home); // back: kept, not made anew
	CHECK(memory.grid("home")->count() == seen);
	CHECK(memory.regions.size() == 1);
	CHECK(memory.known("cave") == nullptr); // indoor maps are no regions of the world map
	CHECK(memory.known("home")->edges[static_cast<size_t>(Side::North)] == "up");
	CHECK(memory.known("home")->tones.size() == static_cast<size_t>(WORLD_MAP_CELLS * WORLD_MAP_CELLS));
}

TEST_CASE("map-screen: the world map places the regions visited by their edges; the party's mark in its own") {
	MapMemory memory;
	memory.enter("home", regionOf("home", "edge north up 1\nedge east right 1\n"));
	memory.enter("up", regionOf("up", "edge south home 1\n"));
	memory.enter("far", regionOf("far")); // no edge leads there from the others
	memory.enter("right", regionOf("right", "edge west home 1\n"));
	const std::vector<WorldPlace> places = worldPlaces(memory.regions);
	CHECK(places[0] == WorldPlace{0, 0});
	CHECK(places[1] == WorldPlace{0, -1});
	CHECK(places[3] == WorldPlace{1, 0});
	CHECK(places[2] == WorldPlace{3, 0}); // right of them all, a column apart
	const ui::Rect r{0.f, 0.f, 80.f, 40.f};
	const std::vector<ui::Rect> rects = worldRects(places, r);
	REQUIRE(rects.size() == 4);
	CHECK(rects[1].y > rects[0].y); // north up
	CHECK(rects[3].x > rects[0].x);
	CHECK(rects[0].w == doctest::Approx(rects[0].h));
	for (const ui::Rect& q : rects)
		CHECK((q.x >= r.x && q.y >= r.y && q.x + q.w <= r.x + r.w + 0.01f && q.y + q.h <= r.y + r.h + 0.01f));
	CHECK_FALSE(worldMark(MapMemory{}, r).has_value());
	memory.see("up", 16.f, 48.f, 0.f); // 64 m region: the middle across, three quarters down
	const std::optional<CanvasPoint> mark = worldMark(memory, r);
	REQUIRE(mark.has_value());
	CHECK(mark->x == doctest::Approx(rects[1].x + rects[1].w * 0.25f));
	CHECK(mark->y == doctest::Approx(rects[1].y + rects[1].h * 0.25f));
}

TEST_CASE("map-screen: M opens it only while a conscious member knows cartography; the page's buttons") {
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
	CHECK(mapScreenAt(l, l.page.cx(), l.page.cy()) == MapHit::Page);
	CHECK(mapScreenAt(l, l.close.cx(), l.close.cy()) == MapHit::Close);
	CHECK(mapScreenAt(l, l.map.cx(), l.map.cy()) == MapHit::None);
	for (const ui::Rect& q : {l.map, l.title, l.band, l.page, l.close}) // the party bar is never covered
		CHECK((q.y >= ui::SCREEN_BOTTOM && q.y + q.h <= ui::CANVAS_H && q.x >= 0.f && q.x + q.w <= ui::CANVAS_W));
}
