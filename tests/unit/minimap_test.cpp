// The party bar's minimap (plan party-ui): the tones of the cells around the party, north up; outdoors the surface
// and the water, indoors the floor the party could stand on.
#include "../../external/doctest/doctest.h"
#include "../../src/world/minimap.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

namespace {

// A 4 x 2 cell region (8 x 4 m): the west half grass, the east half road; the south-east cell under the water.
Region smallRegion() {
	MapErrors errors("r");
	Region region;
	region.text = parseRegionText(
		"region r\nheights h.png scale 1 base 0\nsurfaces s.png\nsurface 0 grass\nsurface 3 road\nwater 0.5\n",
		errors
	);
	buildRegion(region, {5, 5, 5, 5, 5, 5, 5, 0}, 4, 2, {0, 0, 3, 3, 0, 0, 3, 3}, 4, 2, errors);
	REQUIRE(errors.empty());
	return region;
}

Sector sector(const std::string& texture, float floor, std::vector<PlanPoint> points) {
	Sector s;
	s.floor.height = floor;
	s.ceiling.height = floor + 3.f;
	s.floorTexture = texture;
	s.points = std::move(points);
	return s;
}

} // namespace

TEST_CASE("minimap outdoors: north row first, west to east; water under its height; nothing outside the region") {
	const Region region = smallRegion();
	// 8 cells of 1 m over 8 x 8 m centred on (4, 2): the region fills rows 2 to 5 (z 0 to 4).
	const MinimapArea area{4.f, 2.f, 8.f, 8};
	CHECK(area.cellX(0) == doctest::Approx(0.5f));
	CHECK(area.cellZ(0) == doctest::Approx(-1.5f));
	const std::vector<MapTone> tones = minimapTones(region, area);
	REQUIRE(tones.size() == 64);
	auto at = [&](int col, int row) { return tones[static_cast<size_t>(row * 8 + col)]; };
	CHECK(at(0, 0) == MapTone::None); // north of the region
	CHECK(at(0, 2) == MapTone::Grass);
	CHECK(at(5, 2) == MapTone::Road);
	CHECK(at(7, 5) == MapTone::Water); // the south-east corner dips under the water
	CHECK(at(0, 5) == MapTone::Grass);
	CHECK(at(0, 7) == MapTone::None);
	// The square's own coordinates: the centre at (0.5, 0.5), north up.
	CHECK(area.u(4.f) == doctest::Approx(0.5f));
	CHECK(area.v(-2.f) == doctest::Approx(1.f));
	CHECK(area.v(6.f) == doctest::Approx(0.f));
}

TEST_CASE("minimap indoors: the floor under the party's storey, its texture's surface; a gallery overhead hidden") {
	Tables tables;
	tables.textures.push_back({"stone", "indoor/stone", SurfaceKind::Rock, 1});
	tables.textures.push_back({"slabs", "indoor/slabs", SurfaceKind::Road, 2});
	IndoorMap map;
	map.floorTexture = "stone";
	map.sectors.push_back(sector("", 0.f, {{0, 0}, {4, 0}, {4, 4}, {0, 4}})); // the hall, the map's stone
	map.sectors.push_back(sector("slabs", 0.f, {{4, 0}, {8, 0}, {8, 4}, {4, 4}})); // a slab room east of it
	map.sectors.push_back(sector("slabs", 5.f, {{0, 0}, {2, 0}, {2, 4}, {0, 4}})); // a gallery high over the hall
	const MinimapArea area{4.f, 2.f, 8.f, 8};
	auto at = [](const std::vector<MapTone>& tones, int col, int row) {
		return tones[static_cast<size_t>(row * 8 + col)];
	};
	const std::vector<MapTone> below = minimapTones(map, tables, area, 0.f);
	CHECK(at(below, 0, 3) == MapTone::Rock); // the hall, not the gallery 5 m up
	CHECK(at(below, 3, 3) == MapTone::Rock);
	CHECK(at(below, 5, 3) == MapTone::Road);
	CHECK(at(below, 0, 0) == MapTone::None);
	const std::vector<MapTone> up = minimapTones(map, tables, area, 5.f);
	CHECK(at(up, 0, 3) == MapTone::Road); // standing in the gallery: its floor
	CHECK(at(up, 3, 3) == MapTone::Rock); // the hall below it, past the gallery's edge
}
