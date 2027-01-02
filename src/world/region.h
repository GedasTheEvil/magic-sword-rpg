#ifndef REGION_H
#define REGION_H

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "map_lines.h"
#include "surface.h"
#include "tables_fwd.h"

// An outdoor region (plan map-outdoor, design.md Maps): a directory content/maps/<name>/ with region.map (the text),
// a heightmap and a surface map. GL-free: the game draws it, the tools and the tests read it.
//
// Space: metres, x east, z south, y up. The PNGs' top row is the north edge (z = 0), their left column the west edge
// (x = 0). Height sample (i, j) stands at (i, j) * CELL_METRES, a cell's north-west corner; surface (i, j) covers the
// cell from there to the next sample. The region spans width * CELL_METRES east and depth * CELL_METRES south; past the
// last sample row and column the heights hold the edge's.

constexpr float CELL_METRES = 2.f;
constexpr int MAX_REGION_CELLS = 256; // a side, design.md

// The walk limit (plan region-borders): the party, the monsters and the walkers keep this far inside the region on all
// four sides; the strip past it is scenery, drawn on into the borderland (borderland.h).
constexpr float WALK_INSET = 8.f;
struct WalkLimit {
	float west = 0.f, north = 0.f, east = 0.f, south = 0.f;
	[[nodiscard]] bool contains(float x, float z) const { return x >= west && z >= north && x <= east && z <= south; }
	// (x, z) moved to the nearest point `margin` inside the limit.
	void keepIn(float& x, float& z, float margin) const;
};

// The four edges, as `edge SIDE ...` names them; north is z = 0.
enum class Side : std::uint8_t { North, East, South, West };
constexpr std::array<const char*, 4> SIDE_NAMES = {"north", "east", "south", "west"};

// Each placed thing keeps its line in region.map, for the errors and the map checks about it.
struct RegionEdge {
	std::string region; // the neighbour; empty: none (the edge is closed)
	int days = 0; // travel days to it
	int line = 0;
	std::string needs; // the quest (quests.tsv) that opens it once done (plan travel-locks); empty: open
	// Plan fort-steward: `with NPC carrying ITEM until QUEST`: open, it is passed only with that follower and that item
	// in the packs, until the quest is done (escortMissing, camp.h). All three or none.
	std::string with, carrying, until;
};

// A villager walking the region (plan village-walkers): `walker ID X Z [radius METRES] [path X,Z;X,Z...]
// [yaw DEG] [practice X,Z]`, an npcs.tsv row with a model. It wanders round (x, z) within the radius, or walks the
// path's points in turn (from (x, z), back and forth), or stands there, looking along `yaw` (plan leitis-guards; else
// any way), or shoots now and then at the target standing at `practice` (plan archer-practice).
struct PlacedWalker {
	std::string id;
	float x = 0.f, z = 0.f;
	float radius = 0.f;
	std::vector<std::pair<float, float>> path; // (x, z) each
	int line = 0;
	std::optional<float> yaw;
	std::optional<std::pair<float, float>> practice;
	std::string key; // its stable key when set (stageRegion); empty: counted from the lines (walkers.cpp)
};

// Reagents growing in the region (plan foraging): `forage ITEM X Z [count N] [radius METRES] [id KEY]`, a
// reagents.tsv row with a plant; `count` spots spread round (x, z) as a monster group (src/rules/forage.h), each picked
// once. `id`: its stable key (lineKey, map_lines.h).
struct PlacedForage {
	std::string item;
	float x = 0.f, z = 0.f;
	int count = 1;
	float radius = 0.f;
	int line = 0;
	std::string key; // its `id` option; empty: none given
};

// A building plot (plan map-stages, map_stages.h): `plot ID X Z yaw DEG [fixed BUILDING] [camp MODEL screen BUILDING
// from QUEST [aside X,Z]]`,
// PLOT_METRES a side round its middle, its front (where the door is) to the south at yaw 0, as a house's. `fixed`: only
// that building (plot_buildings.tsv) goes there, and nowhere else on the map. `camp` (plan fort-steward): the decor
// that stands there in the ruin's place once the quest is done, until something is built, its door to that building's
// screen; an old fire pit marks the place before and after (campFire, map_stages.h). `aside` (plan fort-buildings):
// where it stands meanwhile, while the plot's building goes up or lies burnt.
constexpr float PLOT_METRES = 13.f; // the tavern is 12.5 m wide
struct PlacedPlot {
	std::string id; // what a save names it by
	float x = 0.f, z = 0.f, yawDeg = 0.f;
	std::string fixed;
	int line = 0;
	std::string camp, campScreen, campFrom;
	std::optional<std::pair<float, float>> aside;
};

// `from QUEST` and `until QUEST` on a decor, monster, walker or door line (plan map-stages): it is there once the quest
// is done, until it is.
struct LineGate {
	std::string from, until;
};

// A tree whose fruit the party picks (plan map-items): `fruit_tree DECOR ITEM X Z [yaw DEG] id KEY`. The line stands
// for its `decor` line too: the tree is in RegionText::decor, with its box. DECOR's row has a `fruit`. The picking:
// src/rules/fruit_trees.h. The key is a must: the save counts by it.
struct PlacedFruitTree {
	std::string decor, item;
	float x = 0.f, z = 0.f, yawDeg = 0.f;
	int line = 0;
	std::string key;
};

// The spots of a forage line, (x, z) each: its count spread round its point as a monster group (the golden angle, the
// outer ones at its radius); one: the point.
[[nodiscard]] std::vector<std::pair<float, float>> forageSpread(const PlacedForage& f);
constexpr float FORAGE_REACH = 2.5f; // metres from the party's middle to a spot's: it picks it (src/rules/forage.h)

// A door's target is a building screen or an indoor map's entrance (plan map-links, links.h): `door X Z screen ID
// [yaw DEG]`, `door X Z map NAME entrance ID [yaw DEG]`. NAME is the map's directory in content/maps/. The yaw is the
// way out of it: the party coming out of the map (its exit) stands in front of the door that way, looking that way.
struct RegionDoor {
	float x = 0.f, z = 0.f;
	std::string screen; // `screen ID`; empty for a map door
	std::string map, entrance; // `map NAME entrance ID`
	float yawDeg = 0.f; // 0 north, 90 west
	int line = 0;
};

// A sacred forest (plan reputation; game-lore.md, Sacred forests): `sacred X Z RADIUS NAME...`, a circle where killing
// an animal costs the party its good name with the Balts; the name shows on entering it.
struct SacredForest {
	float x = 0.f, z = 0.f, radius = 0.f;
	std::string name;
	int line = 0;
};

// What is heard at a place of the region (plan nature-ambience): `sound KIND X Z [radius METRES] [path X,Z;X,Z...]`:
// a river (its murmur), a lake (its lapping), a bog (its frogs). In full within the radius of the point, or of the line
// from it through the path's points; fainter farther off (src/world/nature_place.h).
enum class NatureSound : std::uint8_t { River, Lake, Bog };
constexpr std::array<const char*, 3> NATURE_SOUND_NAMES = {"river", "lake", "bog"};
struct RegionSound {
	NatureSound kind = NatureSound::River;
	float x = 0.f, z = 0.f, radius = 0.f;
	std::vector<std::pair<float, float>> path; // (x, z) each
	int line = 0;
};

struct RegionStart {
	float x = 0.f, z = 0.f, yawDeg = 0.f; // yaw 0 looks north
	int line = 0;
};

// What region.map says, before its pictures are read.
struct RegionText {
	MapHeader header; // its name, title, faction, music, ambience, wake (plan map-common)
	std::string heightsFile, surfacesFile; // relative to the region's directory
	float heightScale = 0.f; // metres per grey step
	float heightBase = 0.f; // the height of grey 0
	std::array<std::optional<SurfaceKind>, 256> legend{}; // by palette index
	std::optional<float> water; // the water height; none: no water
	std::array<RegionEdge, 4> edges{}; // by Side
	std::optional<RegionStart> start;
	std::vector<PlacedDecor> decor;
	std::vector<PlacedMonster> monsters;
	std::vector<PlacedWalker> walkers;
	std::vector<PlacedForage> forage;
	std::vector<PlacedFruitTree> fruitTrees;
	std::vector<LyingItem> items; // plan promotion-quests
	std::vector<PlacedChest> chests; // plan dungeon-chests
	std::vector<RegionDoor> doors;
	std::vector<SacredForest> sacred;
	std::vector<RegionSound> sounds; // plan nature-ambience
	std::vector<PlacedPlot> plots; // plan map-stages
	std::map<int, LineGate> gates; // by the line's number (plan map-stages)
};

// The first sacred forest the point lies in; null: none.
[[nodiscard]] const SacredForest* sacredForestAt(const RegionText& text, float x, float z);

// Reads region.map's text; its errors go to `errors`.
RegionText parseRegionText(std::string_view text, MapErrors& errors);

// The decor, monster, walker and forage ids the text names, against the tables: an unknown one (a walker: a person
// without a model; a forage item: not a reagent with a plant) is an error on its line;
// so is an unknown faction.
void checkRegionIds(const RegionText& text, const Tables& tables, MapErrors& errors);

struct Region {
	RegionText text;
	int width = 0, depth = 0; // samples (and cells) along x and z
	std::vector<float> heights; // metres, row by row (north first), width * depth
	std::vector<SurfaceKind> surfaces; // the same

	[[nodiscard]] float sizeX() const { return static_cast<float>(width) * CELL_METRES; }
	[[nodiscard]] float sizeZ() const { return static_cast<float>(depth) * CELL_METRES; }
	[[nodiscard]] bool contains(float x, float z) const { return x >= 0.f && z >= 0.f && x <= sizeX() && z <= sizeZ(); }
	// Where the party may walk (a region too small for WALK_INSET, a test's: the middle half).
	[[nodiscard]] WalkLimit walkLimit() const;
	// Sample (i, j), clamped to the grid.
	[[nodiscard]] float height(int i, int j) const;
	[[nodiscard]] SurfaceKind surface(int i, int j) const;
	// The ground height at any point (bilinear between the samples), clamped to the region.
	[[nodiscard]] float heightAt(float x, float z) const;
	// The surface of the cell the point is in, clamped to the region.
	[[nodiscard]] SurfaceKind surfaceAt(float x, float z) const;
};

// The height a decor row stands at: the ground's, a boat's (its `floats`, plan town-props) the water's over a bed below
// it.
float decorHeight(const Region& region, const DecorRow& row, float x, float z);

// The grids from the pictures' numbers into `region` (its text already parsed): the heights from the greys, the
// surfaces from the palette indices through the legend; then the placed things are checked against the area. A size
// over MAX_REGION_CELLS, two sizes that differ, an index without a legend line and a thing outside are errors.
void buildRegion(
	Region& region,
	const std::vector<std::uint16_t>& greys,
	int greyWidth,
	int greyDepth,
	const std::vector<std::uint8_t>& indices,
	int indexWidth,
	int indexDepth,
	MapErrors& errors
);

// Loads `dir`/region.map and its pictures, its ids checked against `tables`. Errors: the file's lines
// (`dir/region.map:12: ...`) and the pictures'.
std::optional<Region> loadRegion(const std::string& dir, const Tables& tables, std::vector<std::string>& errors);

#endif
