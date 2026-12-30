#ifndef LINKS_H
#define LINKS_H

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "indoor.h"
#include "movement.h"
#include "region.h"
#include "tables_fwd.h"

// Links between the maps (plan map-links, design.md Maps, Links): doors to a building screen or an indoor map's
// entrance, indoor exits back to the region's door, region edges to the neighbour region. GL-free: the game uses a
// door, asks to travel and places the party on arrival; the unit tests and the map checker resolve the same links.
//
// Maps name each other by their directory in content/maps/ (`door 310 40 map test-dungeon entrance south`).

namespace Links {

constexpr float USE_REACH = 2.5f; // metres from the party's centre to a door's line it uses
constexpr float USE_CONE_DEG = 60.f; // a door within this of the way the party looks (either side)
constexpr float DOOR_BELOW = 2.f, DOOR_ABOVE = 3.f; // outdoors: a door's height range round the ground under it
constexpr float OUT_OF_DOOR = 2.f; // coming out of a region door: this far in front of it
constexpr float EDGE_REACH =
	0.6f; // the party at an edge: its centre this near the walk limit (the ground keeps it RADIUS
		  // off); all three from the limit, WALK_INSET inside the region (plan region-borders)
constexpr float EDGE_REARM = 3.f; // after a no, the edge asks again once the party went this far from it
constexpr float EDGE_INSET = 2.f; // over an edge: arriving this far inside the neighbour's opposite edge
constexpr float SEARCH_STEP = 0.5f; // the arrival's search for walkable ground: rings this far apart...
constexpr float SEARCH_RADIUS = 24.f; // ...out to this far

} // namespace Links

// A usable door where it stands: its line in plan (a point outdoors) and the heights the party's feet may be at.
struct DoorSpot {
	PlanPoint a, b;
	float low = 0.f, high = 0.f;
	std::optional<PlanPoint> inside; // indoors: a point on the sector's side of the wall; the party must be on it
};

// The region's doors, in its order.
std::vector<DoorSpot> doorSpots(const Region& region);
// A sector's wall used from inside it (a door, a switch, a mover's face: plan map-movers), its feet within a step of
// the floor at its middle.
DoorSpot wallSpot(const Sector& s, size_t edge);
// The indoor map's doors on their walls, in its order (a door on an unknown sector or edge is a zero spot no one
// reaches: loadIndoor refuses those).
std::vector<DoorSpot> doorSpots(const IndoorMap& map);
// The door the party may use now: within USE_REACH of its line, its feet in its height range, on its side, within
// USE_CONE_DEG of the way it looks (0 north, 90 west); the nearest of those. -1 for none.
int doorInReach(const std::vector<DoorSpot>& doors, const Body& body, float yawDeg);
// How far along a ray from (ox, oy, oz) with unit direction (dx, dy, dz) it meets the door: its line (a region's
// door, a point: a post DOOR_LOOK_RADIUS round it), from its low feet height up to DOOR_LOOK_HEIGHT over the middle of
// its feet range (the ground or the floor); none when it misses (plan classic-mouse-mode: a right-click).
constexpr float DOOR_LOOK_HEIGHT = 2.5f;
constexpr float DOOR_LOOK_RADIUS = 1.f;
std::optional<float> rayHitsDoor(const DoorSpot& door, float ox, float oy, float oz, float dx, float dy, float dz);

// A journey to another map, and where the party arrives in it.
struct Trip {
	std::string map; // the target's directory name in content/maps/
	std::string entrance; // into an indoor map: its entrance (empty: the first)
	// Into a region through an indoor exit: at its door to fromMap (and to fromEntrance, if named).
	std::string fromMap, fromEntrance;
	std::optional<Side> side; // into a region over an edge: at this edge of it...
	float along = 0.f; // ...this far along it (x on north and south, z on east and west)
	float yawDeg = 0.f; // over an edge: the way the party keeps looking
	int days = 0; // over an edge or by coach: the travel days
	// By coach (plan coach): into a region at its door to this building's screen, for `fare` gold.
	std::string stable;
	int fare = 0;
	[[nodiscard]] bool byCoach() const { return !stable.empty(); }
};

// Where the whole party wakes after it went down on the map in directory `here` (plan map-common): at the start of the
// map its header's `wake` names (an indoor map's inherited from its region), else of `here`.
Trip wakeTrip(const MapHeader& header, const std::string& here);

// The trip through a region door to a map (none for a building screen's door).
std::optional<Trip> tripThrough(const RegionDoor& door);
// The trip through an indoor door or exit of the map in directory `here` (none for a building screen's door).
std::optional<Trip> tripThrough(const IndoorDoor& door, const std::string& here);
// Whether a quest is done (questDone, quests.h), asked by the edges and coaches it opens (plan travel-locks). An empty
// function: none is, every way with a `needs` is locked.
using QuestDone = std::function<bool(const std::string& quest)>;
// Whether a way (an edge, a coach route) is open: no `needs`, or that quest done. A locked one is as if not there: no
// prompt, no tile, no name on the map, no message.
[[nodiscard]] bool wayOpen(const std::string& needs, const QuestDone& done);

// The trip over the region's edge `side` from (x, z), looking yawDeg; none for an edge without a neighbour or
// a locked one.
std::optional<Trip>
tripOver(const Region& region, Side side, float x, float z, float yawDeg, const QuestDone& done = {});

// The one ride a stable sells on that weekday (weekdayOf's, plan coach-schedules), or null. A locked one is returned
// too: ask wayOpen.
[[nodiscard]] const CoachRoute* coachOn(const std::vector<CoachRoute>& routes, int weekday);
// That ride when its way is open, else null: what the stable offers that day.
[[nodiscard]] const CoachRoute* openCoachOn(const std::vector<CoachRoute>& routes, int weekday, const QuestDone& done);
// The ride a stable sells (plan coach).
Trip coachTrip(const CoachRoute& route);

// A body from an older save past the walk limit (plan region-borders), moved in to walkable ground EDGE_INSET inside
// it: too far from the edge for it to ask at once. None for one that stands inside.
std::optional<Body> broughtInside(const Ground& ground, const Region& region, const Body& body);

// The edge with an open neighbour the party at (x, z) stands at (within EDGE_REACH; at a corner the nearer one); none
// elsewhere.
std::optional<Side> edgeAt(const Region& region, float x, float z, const QuestDone& done = {});

// An edge the party just came to: one to ask about, or a closed one (no neighbour, or a locked one: they look the
// same).
struct EdgeMet {
	Side side = Side::North;
	bool open = false;
	bool operator==(const EdgeMet&) const = default;
};

// When to ask to travel (plan map-links), or to say that the way on is closed (plan region-borders): once when the
// party reaches an edge; after that, again only once it went EDGE_REARM from that edge (or reached another one, or the
// edge opened meanwhile). A new one for each map entered.
class EdgeWatch {
  public:
	// The edge come to now; none most frames.
	std::optional<EdgeMet> update(const Region& region, float x, float z, const QuestDone& done = {});

  private:
	std::optional<EdgeMet> met_;
};

// Where the party arrives, before it is moved to walkable ground.
struct ArrivalSpot {
	float x = 0.f, z = 0.f;
	float feet = 0.f; // indoors: the entrance's height (the floor under it within a step)
	float yawDeg = 0.f;
};
// In a region: at the door the trip names (to a map or a stable; OUT_OF_DOOR in front of it, looking its yaw), or at
// the edge; by coach to a stable of the party's own that stands no more (plan fort-buildings), at the region's start;
// none, with the error, when the region has no such door.
std::optional<ArrivalSpot> arrivalIn(const Region& region, const Trip& trip, std::string& error);
// In an indoor map: at the entrance; none, with the error, for an unknown one.
std::optional<ArrivalSpot> arrivalIn(const IndoorMap& map, const Trip& trip, std::string& error);

// The body on walkable ground nearest the spot (rings SEARCH_STEP apart out to SEARCH_RADIUS): a footing within a
// step of `feet`, no wall or obstacle pushing it, outdoors no water deeper than it wades (`region` given). None where
// there is none in reach.
std::optional<Body> standNear(const Ground& ground, const Region* region, float x, float z, float feet);

// "smithy_riverdale" -> "Smithy riverdale", "test-dungeon" -> "Test dungeon": the name of a thing without one of its
// own: a map without a `title`, a building without a row.
std::string displayName(std::string_view id);
// A building's shown name (plan door-prompt-names), at its door and over its screen: its buildings.tsv row's.
std::string buildingName(const Tables& tables, std::string_view id);
// What a door in reach says on the message line: "The prince's terem: Space to enter", an indoor map's way out "...:
// Space to go out".
std::string doorPrompt(std::string_view to, bool exit);
// The map directory's name ("content/maps/test/test-region/" -> "test-region"), and a sibling map's directory beside
// it.
std::string mapName(const std::string& dir);
std::string siblingMap(const std::string& dir, const std::string& name);
// A map's shown name (plan kernave-city): its `title` line ("Kernavė"), else displayName of its directory's name.
std::string mapTitle(const MapHeader& header, const std::string& dir);
// The same from the map file in `dir` (region.map or indoor.map); displayName of the directory's name without one.
std::string mapTitle(const std::string& dir);

#endif
