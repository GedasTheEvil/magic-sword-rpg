#ifndef MAP_CHECK_H
#define MAP_CHECK_H

#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "collision.h"
#include "indoor.h"
#include "region.h"
#include "tables_fwd.h"

// The map checker (plan map-check, design.md Maps, Checks): is every shipped map playable? GL-free: bin/mapcheck and
// the unit tests run it. It moves the party's body with the movement itself (moveBody, the body's tuning in body.h,
// the collision boxes), so the checker and the game cannot disagree on a step, a slope or a jump.
//
// Reachability: from every arrival (a region's start, the fronts of its map doors, the edges with a neighbour; an
// indoor map's entrances) the body walks a grid's step in eight directions from every place it reached, jumps where a
// walk is stopped or drops, and rides the lifts. Indoors the movers start at FROM; one opens (a door to its higher
// ceiling, a lift free to stand at either end) once its trigger is in reach: a `use` face, standing in it, a `step` on
// its floor, a switch that names it. A key is taken as carried (no map places an item yet).
//
// Errors: a link without its way back or to a map that is not there; an arrival with no walkable ground near (or
// moved more than ARRIVAL_SLACK to it); a door, exit, switch, mover's trigger or monster out of reach; a place reached
// with no way back to a way out (an exit, a map door, an edge with a neighbour, the start), reported where the one-way
// drop, slope or jump into it starts; a walker's path a wall or a fence shuts with no gap to go round by, a walker or a
// monster placed in a wall (plan creatures-fences). Warnings: more lights than the game draws reaching one place. Notes
// (`-v`): the places reached only by a jump, the size of what was reached. The load errors (intersecting volumes and
// the rest) are the loaders'.

namespace MapCheck {

constexpr float INDOOR_GRID = 0.5f; // metres between the places tried indoors
constexpr float OUTDOOR_GRID = 2.f; // and outdoors: a region's cell
constexpr float MARK_REACH = 20.f; // a spell mark is struck from a place reached this near, in line
constexpr float SPAWN_REACH = 3.f; // a monster within this of a place reached is in reach
constexpr float ARRIVAL_SLACK = 2.f; // an arrival moved farther than this to walkable ground is an error
constexpr float EDGE_SAMPLE = 8.f; // metres between the arrivals tried along an edge with a neighbour
constexpr int MAX_LIFTS = 6; // free floor movers tried at both ends in every combination; more stay at FROM

} // namespace MapCheck

// A light where it shines: a `light` line or a decor flame's.
struct LightSpot {
	float x = 0.f, y = 0.f, z = 0.f;
	float radius = 0.f;
};

// A map as the checker sees it: loaded and checked by its loader, with what blocks the party (its decor's boxes; the
// monsters move, they block no way) and its lights.
struct CheckedMap {
	std::string dir; // content/maps/<name>: its name is the directory's
	std::optional<Region> region; // one of the two
	std::optional<IndoorMap> indoor;
	std::vector<Obstacle> obstacles;
	std::vector<LightSpot> lights;
	const Tables* tables = nullptr; // for an indoor map's spell marks (plan fire-proving-grounds)
	int maxLights = 16; // the game draws this many (Lighting::MAX_LIGHTS)
};

// Another map by its directory name, for the links; null when there is none (or it did not load).
using FindMap = std::function<const CheckedMap*(const std::string& name)>;

struct MapReport {
	std::vector<std::string> errors, warnings, notes; // each `file:line: message` (or `file: message`)
};

MapReport checkMap(const CheckedMap& map, const FindMap& find);

// The coaches sold behind the region's doors, and by a stable its plots may take (plan fort-buildings) (plan coach):
// each leads to a region with a door to its stable, which sells a ride back to a stable here; none leaves a `slavic` or
// `germanic` region on the seventh day.
void checkCoaches(const CheckedMap& map, const Tables& tables, const FindMap& find, std::vector<std::string>& errors);

// The map's `music` track (its own or its exit region's; plan map-music) has a file in `musicDir`; `none` or no line:
// nothing to find.
void checkMusic(const CheckedMap& map, const std::string& musicDir, std::vector<std::string>& errors);

// The map's `ambience` line and its `sound` lines (plan nature-ambience): a region's is `nature`, an indoor map's a
// file in `natureDir` (or its region's `nature`: silent), either `none`; a river's or a lake's line runs along water, a
// bog's over moss, each of its points within its radius of it.
void checkAmbience(const CheckedMap& map, const std::string& natureDir, std::vector<std::string>& errors);

#endif
