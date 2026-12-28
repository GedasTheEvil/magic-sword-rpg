#ifndef INDOOR_H
#define INDOOR_H

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "map_lines.h"
#include "tables_fwd.h"

// An indoor map (plan map-indoor, design.md Maps): a directory content/maps/<name>/ with indoor.map, sectors as Doom's
// and Build's. A sector is a polygon in plan with a floor and a ceiling height (each may slope); sectors may overlap
// in plan where their height ranges do not (a gallery over a hall). Two sectors join through an edge both have (the
// same two end points, the other way round) where their heights meet; elsewhere an edge is a wall. GL-free: the game
// builds the mesh (indoor_mesh.h) and draws it, the tools and the tests read it.
//
// Space as the regions': metres, x east, z south, y up.

// A point in plan.
struct PlanPoint {
	float x = 0.f, z = 0.f;
	[[nodiscard]] bool operator==(const PlanPoint&) const = default;
};

// A height over the plan: `height` at the polygon's first point, rising dx a metre east and dz a metre south.
struct PlanHeight {
	float height = 0.f;
	float dx = 0.f, dz = 0.f;
	[[nodiscard]] float at(PlanPoint origin, float x, float z) const {
		return height + dx * (x - origin.x) + dz * (z - origin.z);
	}
	[[nodiscard]] bool sloped() const { return dx != 0.f || dz != 0.f; }
};

constexpr float TEXTURE_METRES = 2.f; // a texture's side on a wall, floor or ceiling (design.md, Looks)

struct Sector {
	std::string id;
	std::vector<PlanPoint> points; // clockwise seen from above with north up (the top-down map's way)
	PlanHeight floor, ceiling;
	std::string floorTexture, ceilingTexture, wallTexture; // textures.tsv rows
	int line = 0;

	[[nodiscard]] float floorAt(float x, float z) const { return floor.at(points.front(), x, z); }
	[[nodiscard]] float ceilingAt(float x, float z) const { return ceiling.at(points.front(), x, z); }
	// Edge e runs from points[e] to the next point.
	[[nodiscard]] PlanPoint edgeEnd(size_t e) const { return points[(e + 1) % points.size()]; }
	// Inside the polygon in plan, its edges included.
	[[nodiscard]] bool contains(float x, float z) const;
	// Whether edge e is also an edge of `other`, the other way round (the two may join through it).
	[[nodiscard]] bool joinsAt(size_t e, const Sector& other) const;
};

// `wall SECTOR EDGE tex ID [scale S] [offset U,V]`: one edge's own texture, its size (2 m times S) and shift (metres).
struct WallLook {
	std::string sector;
	int edge = 0;
	std::string texture;
	float scale = 1.f;
	float offsetU = 0.f, offsetV = 0.f;
	int line = 0;
};

struct IndoorLight {
	float x = 0.f, y = 0.f, z = 0.f;
	float radius = 0.f; // metres; nothing lit past it
	float r = 1.f, g = 1.f, b = 1.f;
	float flicker = 0.f; // 0 steady, 1 a strong fire flicker
	int line = 0;
};

// Where the party comes in (from a door, plan map-links; `bin/game --map` uses the first): it stands on the floor
// under (x, y, z), looking yawDeg (0 north, 90 west).
struct Entrance {
	std::string id;
	float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	int line = 0;
};

// A door on a sector's wall (plan map-links, links.h), used from inside the sector: `door SECTOR EDGE screen ID`, `door
// SECTOR EDGE map NAME entrance ID` (another indoor map's entrance), or an exit back out: `exit SECTOR EDGE map REGION
// [entrance ID]`, to the region's door that leads here (to this entrance, if named). NAME and REGION are directories
// in content/maps/.
struct IndoorDoor {
	std::string sector;
	int edge = 0;
	std::string screen; // `screen ID`; empty for a map door
	std::string map, entrance; // `map NAME entrance ID`; an exit's region and the optional entrance
	bool exit = false;
	int line = 0;
};

// A moving part (plan map-movers, design.md Maps): `mover SECTOR floor|ceil FROM TO speed S trigger use|step|switch
// [key ITEM] [secret DIFFICULTY] [stay|return SECONDS]`. The sector's floor or ceiling (its height at the first point;
// a slope keeps) starts at FROM and moves to TO at S metres a second when triggered, back to FROM on the next trigger;
// `return` brings it back by itself after SECONDS at TO (`stay`, the default: it stays). A door lifts its ceiling (FROM
// its floor: shut), a lift its floor, a secret wall is a door whose faces keep the wall's texture. The sector line
// gives the shape the checks read; the mover's two ends are checked as well.
enum class MoverPart : std::uint8_t { Floor, Ceiling };
// use: the party uses one of its faces (the walls of the sectors it joins, from their side) or stands in it; step: the
// party steps onto its floor; switch: only a `switch` moves it (a switch moves any mover).
enum class MoverTrigger : std::uint8_t { Use, Step, Switch };

struct IndoorMover {
	std::string sector;
	MoverPart part = MoverPart::Ceiling;
	float from = 0.f, to = 0.f;
	float speed = 1.f; // metres a second
	MoverTrigger trigger = MoverTrigger::Use;
	std::string key; // an item id (items/*.tsv) some member must carry; empty: none
	std::optional<float> returnSeconds; // none: it stays
	// `secret DIFFICULTY` (plan traps-secret-doors): a door in a wall that looks like the wall until the party
	// perceives it (src/rules/traps.h); it opens to the use key all the same, once and for good.
	std::optional<int> secret;
	int line = 0;
};
// A secret door's face, metres: the crack drawn round it is one model (tools/blender/models/traps.py).
constexpr float SECRET_WIDTH = 1.6f, SECRET_HEIGHT = 2.1f;

// `trap ID SECTOR KIND DIFFICULTY` (plan traps-secret-doors, src/rules/traps.h): a traps.tsv row under the sector's
// floor, set off once by a step onto it. The perceptive see its plate at the sector's middle: a sector a stride wide.
struct IndoorTrap {
	std::string id; // what a save names it by
	std::string sector, trap;
	int difficulty = 1;
	int line = 0;
};

// `switch SECTOR wall EDGE moves SECTOR...`: a switch on a sector's wall, used from inside that sector, triggers the
// movers of the sectors it names.
struct IndoorSwitch {
	std::string sector;
	int edge = 0;
	std::vector<std::string> moves;
	int line = 0;
};

// A spell mark (plan fire-proving-grounds, spell_marks.h): `mark ID DECOR X Y Z spell SPELL becomes DECOR|none [yaw
// DEG] [moves SECTOR...] [hint WORDS...] [says WORDS...]`. The decor stands there until a missile of the spell
// (spells.tsv, a bolt or sparks) hits it; then the other one, or nothing. `moves`: doors (movers of the ceiling,
// `trigger switch`, staying) that open once every mark naming them is struck. `hint`: what the message line says as the
// party comes near; `says`: as it is struck.
struct IndoorMark {
	std::string id; // what a save names it by
	std::string decor, becomes; // decor.tsv rows; becomes empty: nothing left
	float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	std::string spell;
	std::vector<std::string> moves;
	std::string hint, says;
	int line = 0;
};

struct IndoorMap {
	MapHeader header; // its name, title, faction, music, ambience, wake (plan map-common); loadIndoor inherits
	// the missing ones from the region its exit leads to
	float ambient = 0.1f; // the light where no lamp reaches, 0 to 1
	std::optional<float>
		water; // `water HEIGHT` (plan bog-cave): standing water over every floor below it, as a region's;
	// never deeper than the party wades, so nothing walks or paths otherwise for it
	std::string floorTexture, ceilingTexture, wallTexture; // the `textures` line: a sector's without its own
	std::vector<Sector> sectors;
	std::vector<WallLook> walls;
	std::vector<IndoorLight> lights;
	std::vector<PlacedDecor> decor; // `decor ID X Y Z [yaw DEG]`
	std::vector<LyingItem> items; // `item ID X Y Z [yaw DEG] [id KEY]` (plan promotion-quests)
	std::vector<PlacedChest> chests; // `chest ID X Y Z level N ...` (plan dungeon-chests)
	std::vector<PlacedMonster> monsters; // `monster ID X Y Z [count N] [radius METRES]` (plan bat-cave)
	std::vector<Entrance> entrances;
	std::vector<IndoorDoor> doors;
	std::vector<IndoorMover> movers;
	std::vector<IndoorSwitch> switches;
	std::vector<IndoorMark> marks;
	std::vector<IndoorTrap> traps;

	[[nodiscard]] const Sector* sector(std::string_view id) const;
	[[nodiscard]] const Entrance* entrance(std::string_view id) const;
	// The sector's index; -1 for none.
	[[nodiscard]] int sectorIndex(std::string_view id) const;
	// The index of the sector whose volume holds the point (floor and ceiling included); -1 for none.
	[[nodiscard]] int sectorHolding(float x, float y, float z) const;
	// The index of the sector with the highest floor under (x, z) at most `reach` over y (plan bat-cave: where a
	// monster stands or flies over); -1 for none.
	[[nodiscard]] int sectorUnder(float x, float y, float z, float reach) const;
};

// Reads indoor.map's text; its errors go to `errors`. Each line is read alone: the checks that need the whole map are
// checkIndoor's.
IndoorMap parseIndoorText(std::string_view text, MapErrors& errors);

// The checks over the whole map: each polygon (3 points or more, not crossing itself, wound clockwise), each sector's
// floor under its ceiling, unique ids, the `wall` lines' sectors and edges, sector volumes that intersect, the lights,
// decor and entrances inside a sector, the doors' sectors and edges, the texture and decor ids against the tables, and
// the movers (plan map-movers: one per sector and part, its ends on the right side of the other surface, no volume
// intersecting at either end, its key an item), the switches (their walls, the sectors they move) and the spell marks
// (their decor and spell, a scroll that casts it, the doors they open).
void checkIndoor(const IndoorMap& map, const Tables& tables, MapErrors& errors);

// The header lines the map lacks (faction, tax, music, ambience, wake) from the region its first exit leads to, beside
// `dir` (plan map-common); none without an exit or that region.
void inheritFromExit(IndoorMap& map, const std::string& dir);

// Loads `dir`/indoor.map and checks it, its header inherited (inheritFromExit). Errors as `dir/indoor.map:12: ...`.
std::optional<IndoorMap> loadIndoor(const std::string& dir, const Tables& tables, std::vector<std::string>& errors);

// --- Plan geometry, for the checks, the mesh and the tests ---

// Twice the polygon's signed area: above 0 clockwise seen from above with north up (x right, z down).
float signedArea2(const std::vector<PlanPoint>& points);
// Whether two edges that are not neighbours touch or cross.
bool crossesItself(const std::vector<PlanPoint>& points);
// The polygon in triangles (indices into points), ear by ear; for a simple clockwise polygon.
std::vector<int> triangulate(const std::vector<PlanPoint>& points);
// Where the two sectors' volumes overlap by more than a hair: a point in plan inside both, at which the overlap is
// thickest; none when they do not (sectors that only touch, or one above the other).
std::optional<PlanPoint> volumeOverlap(const Sector& a, const Sector& b);

#endif
