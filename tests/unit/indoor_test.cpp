// Indoor maps (plan map-indoor): indoor.map's keywords and errors, the polygon checks, the join of two sectors, the
// volume overlap check, the floor under the party, the mesh.
#include "../../external/doctest/doctest.h"
#include "../../src/world/indoor.h"
#include "../../src/world/indoor_mesh.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

namespace {

const std::string HEAD = "indoor test\ntextures stone stone stone\n";

std::vector<std::string> stripped(const MapErrors& errors) {
	std::vector<std::string> out;
	for (const std::string& e : errors.all())
		out.push_back(e.substr(2)); // "m:"
	return out;
}

bool anyHas(const std::vector<std::string>& list, const std::string& part) {
	for (const std::string& s : list)
		if (s.find(part) != std::string::npos)
			return true;
	return false;
}

Tables smallTables() {
	Tables t;
	t.textures.push_back({"stone", "indoor/stone", SurfaceKind::Rock, 1});
	t.textures.push_back({"slabs", "indoor/slabs", SurfaceKind::Road, 2});
	t.decor.push_back({"torch", "Torch", "torch", "torch", FlameKind::Torch, 0.f, 1.7f, 0.25f, 1});
	return t;
}

// The errors of parsing and checking `text` (HEAD and an entrance added unless `bare`).
std::vector<std::string> errorsOf(const std::string& text, bool bare = false) {
	MapErrors errors("m");
	const IndoorMap map = parseIndoorText(bare ? text : HEAD + text, errors);
	checkIndoor(map, smallTables(), errors);
	return stripped(errors);
}

IndoorMap mapOf(const std::string& text) {
	MapErrors errors("m");
	IndoorMap map = parseIndoorText(HEAD + text, errors);
	checkIndoor(map, smallTables(), errors);
	for (const std::string& e : errors.all())
		MESSAGE(e);
	REQUIRE(errors.empty());
	return map;
}

// A 4 x 4 m room at the origin with floor 0 and ceiling 3, its edges north, east, south, west.
const std::string ROOM = "sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\nentrance in 2 0 2\n";

} // namespace

TEST_CASE("indoor.map: every keyword read") {
	const IndoorMap map = mapOf(
		"ambient 0.2\n"
		"sector hall floor 0 ceil 3 floor-tex slabs wall-tex stone floor-slope 0.5,0 poly 0,0 4,0 4,4 0,4\n"
		"wall hall 2 tex slabs scale 2 offset 0.5,1\n"
		"light 2 2 2 radius 6 colour 1 0.6 0.3 flicker 0.5\n"
		"decor torch 1 1.5 1 yaw 90\n"
		"entrance south 2 1 3 yaw 180\n"
	);
	CHECK(map.name == "test");
	CHECK(map.ambient == doctest::Approx(0.2f));
	CHECK(map.floorTexture == "stone");
	REQUIRE(map.sectors.size() == 1);
	const Sector& s = map.sectors[0];
	CHECK(s.id == "hall");
	CHECK(s.points.size() == 4);
	CHECK(s.points[1] == PlanPoint{4.f, 0.f});
	CHECK(s.floorTexture == "slabs");
	CHECK(s.ceilingTexture.empty());
	CHECK(s.floorAt(2.f, 3.f) == doctest::Approx(1.f)); // 0.5 a metre east of the first point
	CHECK(s.ceilingAt(2.f, 3.f) == doctest::Approx(3.f));
	REQUIRE(map.walls.size() == 1);
	CHECK(map.walls[0].edge == 2);
	CHECK(map.walls[0].scale == doctest::Approx(2.f));
	CHECK(map.walls[0].offsetV == doctest::Approx(1.f));
	REQUIRE(map.lights.size() == 1);
	CHECK(map.lights[0].radius == doctest::Approx(6.f));
	CHECK(map.lights[0].g == doctest::Approx(0.6f));
	CHECK(map.lights[0].flicker == doctest::Approx(0.5f));
	REQUIRE(map.decor.size() == 1);
	CHECK(map.decor[0].y == doctest::Approx(1.5f));
	REQUIRE(map.entrance("south") != nullptr);
	CHECK(map.entrance("south")->yawDeg == doctest::Approx(180.f));
}

TEST_CASE("indoor.map: line errors") {
	CHECK(anyHas(errorsOf("", true), "no 'indoor NAME' line"));
	CHECK(anyHas(errorsOf("indoor x\n" + ROOM, true), "no 'textures FLOOR CEIL WALL' line"));
	CHECK(anyHas(errorsOf("sector room floor 0 ceil 3 poly 0,0 4,0 4,4 0,4\n"), "no 'entrance ID X Y Z' line"));
	CHECK(anyHas(errorsOf(ROOM + "tunnel 1 2\n"), "5: unknown keyword 'tunnel'"));
	CHECK(anyHas(errorsOf(ROOM + "ambient 2\n"), "ambient must be 0 to 1"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 0,0 4,0 4,4\n" + ROOM), "no 'poly X,Z X,Z X,Z ...'"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,0 4;0 4,4\n" + ROOM), "poly point '4;0' is not X,Z"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 floor-slope 1 poly 0,0 4,0 4,4\n" + ROOM), "is not DX,DZ"));
	CHECK(anyHas(errorsOf("sector a floor low ceil 3 poly 0,0 4,0 4,4\n" + ROOM), "floor 'low' is not a number"));
	CHECK(anyHas(errorsOf(ROOM + "light 2 2 2 radius 0 colour 1 1 1\n"), "radius must be above 0"));
	CHECK(anyHas(errorsOf(ROOM + "light 2 2 2 radius 5 colour 1 1 1 flicker 3\n"), "flicker must be 0 to 1"));
	CHECK(anyHas(errorsOf(ROOM + "wall room 1 tex stone offset 1\n"), "offset '1' is not U,V"));
	CHECK(anyHas(errorsOf(ROOM + "textures a b c\n"), "'textures' again (first on line 2)"));
}

TEST_CASE("indoor.map: the polygon checks") {
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,0 4,0\n" + ROOM), "sector a has 2 points, not 3 or more"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,4 4,4 4,0 0,0\n" + ROOM), "sector a is wound anticlockwise"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,0 4,4 4,0 0,4\n" + ROOM), "polygon crosses itself"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,0 4,0 4,0 0,4\n" + ROOM), "has point 4,0 twice"));
	CHECK(anyHas(errorsOf("sector a floor 0 ceil 3 poly 0,0 2,0 4,0\n" + ROOM), "sector a has no area"));
	CHECK(anyHas(
		errorsOf("sector a floor 3 ceil 3 poly 10,0 14,0 14,4\n" + ROOM),
		"sector a's floor is not under its ceiling at 10,0"
	));
	// A slope that lifts the floor through the ceiling at the far corner only.
	CHECK(anyHas(
		errorsOf("sector a floor 0 ceil 3 floor-slope 1,0 poly 10,0 14,0 14,4\n" + ROOM),
		"floor is not under its ceiling at 14,0"
	));
	CHECK(anyHas(errorsOf(ROOM + "sector room floor 0 ceil 3 poly 10,0 14,0 14,4\n"), "sector 'room' again"));
	// Concave is fine.
	CHECK(errorsOf("sector l floor 0 ceil 3 poly 10,0 12,0 12,2 14,2 14,4 10,4\n" + ROOM).empty());
}

TEST_CASE("indoor.map: ids, edges and the things inside a sector") {
	CHECK(anyHas(
		errorsOf("sector a floor 0 ceil 3 wall-tex marble poly 10,0 14,0 14,4\n" + ROOM),
		"unknown texture 'marble'"
	));
	CHECK(anyHas(errorsOf(ROOM + "wall hall 0 tex stone\n"), "no sector 'hall'"));
	CHECK(anyHas(errorsOf(ROOM + "wall room 4 tex stone\n"), "sector room has edges 0 to 3, not 4"));
	CHECK(anyHas(errorsOf(ROOM + "decor vase 1 0 1\n"), "unknown decor 'vase'"));
	CHECK(anyHas(errorsOf(ROOM + "decor torch 9 0 1\n"), "decor torch at 9,1 height 0 is in no sector"));
	CHECK(anyHas(errorsOf(ROOM + "light 2 4 2 radius 5 colour 1 1 1\n"), "the light at 2,2 height 4 is in no sector"));
	CHECK(anyHas(errorsOf(ROOM + "entrance in 1 0 1\n"), "entrance 'in' again"));
	CHECK(errorsOf(ROOM + "light 2 3 2 radius 5 colour 1 1 1\ndecor torch 0 1 2\n").empty()); // on the edges
}

TEST_CASE("plan geometry: area, crossing, triangles") {
	const std::vector<PlanPoint> square = {{0, 0}, {4, 0}, {4, 4}, {0, 4}};
	CHECK(signedArea2(square) == doctest::Approx(32.f)); // clockwise with north up: above 0
	CHECK_FALSE(crossesItself(square));
	CHECK(crossesItself({{0, 0}, {4, 4}, {4, 0}, {0, 4}}));
	CHECK(crossesItself({{0, 0}, {4, 0}, {4, 4}, {2, 0}})); // a point on another edge
	CHECK(triangulate(square).size() == 6);
	// An L: six points, four triangles, the notch left out.
	const std::vector<PlanPoint> l = {{0, 0}, {2, 0}, {2, 2}, {4, 2}, {4, 4}, {0, 4}};
	const std::vector<int> tris = triangulate(l);
	REQUIRE(tris.size() == 12);
	float area = 0.f;
	for (size_t t = 0; t < tris.size(); t += 3)
		area += signedArea2(
			{l[static_cast<size_t>(tris[t])], l[static_cast<size_t>(tris[t + 1])], l[static_cast<size_t>(tris[t + 2])]}
		);
	CHECK(area == doctest::Approx(signedArea2(l))); // all clockwise, nothing twice
}

TEST_CASE("volume overlap: rooms over rooms are fine, intersecting volumes are not") {
	auto sector = [](float floor, float ceil, std::vector<PlanPoint> points) {
		Sector s;
		s.floor.height = floor;
		s.ceiling.height = ceil;
		s.points = std::move(points);
		return s;
	};
	const Sector hall = sector(0, 4, {{0, 0}, {8, 0}, {8, 8}, {0, 8}});
	// A gallery over part of the hall, its floor on the hall's ceiling: touching, no overlap.
	CHECK_FALSE(volumeOverlap(hall, sector(4, 7, {{0, 0}, {8, 0}, {8, 2}, {0, 2}})));
	// Side by side, sharing an edge.
	CHECK_FALSE(volumeOverlap(hall, sector(0, 4, {{8, 0}, {12, 0}, {12, 8}, {8, 8}})));
	// The same polygon at the same heights.
	CHECK(volumeOverlap(hall, hall));
	// Inside it, lower than its ceiling.
	CHECK(volumeOverlap(hall, sector(3, 6, {{2, 2}, {4, 2}, {4, 4}, {2, 4}})));
	// A cross: no point of either inside the other, only the edges crossing.
	CHECK(volumeOverlap(hall, sector(1, 2, {{3, -2}, {5, -2}, {5, 10}, {3, 10}})));
	// A ramp under a bridge: the ramp rises 0.5 a metre east (floor 0 to 6, ceiling 2 to 8); the bridge (5 to 7) is
	// above it at its foot and in its way further up.
	const Sector ramp = [&] {
		Sector s = sector(0, 2, {{0, 0}, {12, 0}, {12, 2}, {0, 2}});
		s.floor.dx = 0.5f;
		s.ceiling.dx = 0.5f;
		return s;
	}();
	CHECK_FALSE(volumeOverlap(ramp, sector(5, 7, {{0, -2}, {2, -2}, {2, 4}, {0, 4}})));
	CHECK(volumeOverlap(ramp, sector(5, 7, {{8, -2}, {10, -2}, {10, 4}, {8, 4}})));
	// The checker names the pair.
	CHECK(anyHas(
		errorsOf(ROOM + "sector box floor 1 ceil 2 poly 1,1 3,1 3,3 1,3\n"),
		"sector box's volume intersects sector room's (line 3)"
	));
}

TEST_CASE("joins: the wall left between two sectors") {
	// room (floor 0, ceiling 3) and a step east of it (floor 0.5, ceiling 2.5), sharing the edge x = 4.
	const IndoorMap map = mapOf(ROOM + "sector step floor 0.5 ceil 2.5 poly 4,0 8,0 8,4 4,4\n");
	// room's east edge (1): the riser below the step's floor and the lintel above its ceiling, seen from the room.
	const std::vector<WallPiece> east = wallPieces(map, 0, 1);
	REQUIRE(east.size() == 2);
	CHECK(east[0].lo0 == doctest::Approx(0.f));
	CHECK(east[0].hi0 == doctest::Approx(0.5f));
	CHECK(east[1].lo1 == doctest::Approx(2.5f));
	CHECK(east[1].hi1 == doctest::Approx(3.f));
	// step's west edge (3): it sees nothing, its range lies within the room's.
	CHECK(wallPieces(map, 1, 3).empty());
	// An edge with no neighbour is a full wall.
	const std::vector<WallPiece> north = wallPieces(map, 0, 0);
	REQUIRE(north.size() == 1);
	CHECK(north[0].hi1 == doctest::Approx(3.f));
	// Sectors that share an edge's line but not its end points do not join.
	const IndoorMap apart = mapOf(ROOM + "sector side floor 0 ceil 3 poly 4,0 8,0 8,2 4,2\n");
	CHECK(wallPieces(apart, 0, 1).size() == 1);
}

TEST_CASE("joins: an edge open to two sectors, one over the other") {
	// The hall's west part is under a gallery (hall_low, ceiling 4; gallery 4 to 8); its east part is open (0 to 8).
	const IndoorMap map = mapOf(
		"sector hall_low floor 0 ceil 4 poly 0,0 4,0 4,4 0,4\n"
		"sector gallery floor 4 ceil 8 poly 0,0 4,0 4,4 0,4\n"
		"sector hall_open floor 0 ceil 8 poly 4,0 8,0 8,4 4,4\n"
		"entrance in 6 0 2\n"
	);
	CHECK(wallPieces(map, 2, 3).empty()); // the open hall sees through to both
	CHECK(wallPieces(map, 1, 1).empty()); // the gallery's edge: a drop into the hall
	CHECK(map.floorUnder(2.f, 2.f, 4.f, 0.5f) == doctest::Approx(4.f)); // on the gallery
	CHECK(map.floorUnder(2.f, 2.f, 0.f, 0.5f) == doctest::Approx(0.f)); // under it
	CHECK(map.floorUnder(6.f, 2.f, 4.f, 0.5f) == doctest::Approx(0.f)); // stepped off: falls
	CHECK_FALSE(map.floorUnder(9.f, 2.f, 0.f, 0.5f)); // outside every sector
	CHECK(map.sectorHolding(2.f, 6.f, 2.f) == 1);
}

TEST_CASE("the mesh: floors, ceilings, walls per texture") {
	const IndoorMap map = mapOf(
		ROOM + "sector step floor 0.5 ceil 2.5 floor-tex slabs poly 4,0 8,0 8,4 4,4\nwall room 0 tex slabs\n"
	);
	const std::vector<SurfaceMesh> meshes = buildIndoorMesh(map);
	REQUIRE(meshes.size() == 2);
	CHECK(meshes[0].texture == "stone");
	CHECK(meshes[1].texture == "slabs");
	// stone: room's floor and ceiling (4), its east, south, west walls (riser and lintel east: 4 + 2 + 2), the step's
	// ceiling (2) and its three outer walls (6). slabs: room's north wall (2), the step's floor (2).
	CHECK(meshes[0].triangles() == 4 + 8 + 2 + 6);
	CHECK(meshes[1].triangles() == 4);
	// A floor faces up, a ceiling down.
	CHECK(meshes[1].vertices[SurfaceMesh::VERTEX_FLOATS * 4 + 4] == doctest::Approx(1.f)); // the step's floor
	CHECK(meshes[0].vertices[SurfaceMesh::VERTEX_FLOATS * 4 + 4] == doctest::Approx(-1.f)); // room's ceiling
	// A wall's texture runs along it in metres: the north wall is 4 m long, 2 textures.
	const float* last = &meshes[1].vertices[SurfaceMesh::VERTEX_FLOATS * 1];
	CHECK(last[6] == doctest::Approx(2.f));
}

TEST_CASE("textures.tsv: rows, defaults and errors") {
	MapErrors errors("t");
	const std::vector<TextureRow> rows = parseTextures(
		"id\tpicture\tsurface\nwall_stone\t\trock\nmoss\tcave/moss\tgrass\nbad\t\tlava\n",
		errors
	);
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].picture == "indoor/wall_stone");
	CHECK(rows[1].picture == "cave/moss");
	CHECK(rows[1].surface == SurfaceKind::Grass);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("t:4:") == 0);
}

TEST_CASE("the mesh: every triangle's front face looks the way its normal does") {
	// A sloped floor, a concave room, a step: all faces, culled the GL way (anticlockwise in front), look inwards.
	const IndoorMap map = mapOf(
		ROOM + "sector step floor 0.5 ceil 2.5 floor-slope 0.1,0 poly 4,0 8,0 8,4 4,4\n"
			   "sector l floor 0 ceil 3 poly 10,0 12,0 12,2 14,2 14,4 10,4\n"
	);
	int checked = 0;
	for (const SurfaceMesh& m : buildIndoorMesh(map))
		for (size_t t = 0; t < m.indices.size(); t += 3) {
			auto at = [&](size_t k) { return &m.vertices[m.indices[t + k] * SurfaceMesh::VERTEX_FLOATS]; };
			const float *a = at(0), *b = at(1), *c = at(2);
			const float u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
			const float v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
			const float face[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
			CHECK(face[0] * a[3] + face[1] * a[4] + face[2] * a[5] > 0.f);
			checked++;
		}
	CHECK(checked > 30);
}
