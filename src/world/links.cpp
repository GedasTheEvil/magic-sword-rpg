#include "links.h"
#include "../core/paths.h"
#include "people_row.h"
#include "map_lines.h"
#include "tables.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <numbers>
#include <sstream>

namespace {

using namespace Links;

constexpr float SIDE_EPS = 1e-3f;
constexpr float INSIDE_PROBE = 0.1f; // metres off a wall's middle: the sector's side of it

float cross(PlanPoint a, PlanPoint b, float px, float pz) {
	return (b.x - a.x) * (pz - a.z) - (b.z - a.z) * (px - a.x);
}

// The point of segment ab nearest (px, pz).
PlanPoint nearestOn(PlanPoint a, PlanPoint b, float px, float pz) {
	const float dx = b.x - a.x, dz = b.z - a.z;
	const float len2 = dx * dx + dz * dz;
	if (len2 <= 0.f)
		return a;
	const float t = std::clamp(((px - a.x) * dx + (pz - a.z) * dz) / len2, 0.f, 1.f);
	return {a.x + t * dx, a.z + t * dz};
}

// The way a yaw looks in plan: 0 north (-z), 90 west (-x).
PlanPoint lookOf(float yawDeg) {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	return {-std::sin(yaw), -std::cos(yaw)};
}

Side opposite(Side side) {
	switch (side) {
	case Side::North:
		return Side::South;
	case Side::South:
		return Side::North;
	case Side::East:
		return Side::West;
	case Side::West:
		return Side::East;
	}
	return Side::North;
}

// The party's centre from the region's edge `side`.
// Metres to the walk limit on that side.
float distanceTo(const Region& region, Side side, float x, float z) {
	const WalkLimit limit = region.walkLimit();
	switch (side) {
	case Side::North:
		return z - limit.north;
	case Side::South:
		return limit.south - z;
	case Side::West:
		return x - limit.west;
	case Side::East:
		return limit.east - x;
	}
	return 0.f;
}

// The nearest side within EDGE_REACH that `counts`.
template <typename Counts> std::optional<Side> sideAt(const Region& region, float x, float z, const Counts& counts) {
	std::optional<Side> at;
	float nearest = EDGE_REACH;
	for (size_t s = 0; s < SIDE_NAMES.size(); s++) {
		const auto side = static_cast<Side>(s);
		const float d = distanceTo(region, side, x, z);
		if (d <= nearest && counts(region.text.edges[s])) {
			at = side;
			nearest = d;
		}
	}
	return at;
}

} // namespace

std::vector<DoorSpot> doorSpots(const Region& region) {
	std::vector<DoorSpot> spots;
	for (const RegionDoor& d : region.text.doors) {
		const float ground = region.heightAt(d.x, d.z);
		spots.push_back({{d.x, d.z}, {d.x, d.z}, ground - DOOR_BELOW, ground + DOOR_ABOVE, std::nullopt});
	}
	return spots;
}

DoorSpot wallSpot(const Sector& s, size_t edge) {
	const PlanPoint a = s.points[edge], b = s.edgeEnd(edge);
	const PlanPoint mid = {(a.x + b.x) / 2.f, (a.z + b.z) / 2.f};
	const float len = std::hypot(b.x - a.x, b.z - a.z);
	// Clockwise (north up): the inside is right of the edge's way, (-dz, dx).
	const PlanPoint normal = {-(b.z - a.z) / len, (b.x - a.x) / len};
	PlanPoint inside = {mid.x + normal.x * INSIDE_PROBE, mid.z + normal.z * INSIDE_PROBE};
	if (!s.contains(inside.x, inside.z))
		inside = {mid.x - normal.x * INSIDE_PROBE, mid.z - normal.z * INSIDE_PROBE};
	const float floor = s.floorAt(mid.x, mid.z);
	return {a, b, floor - BodyTuning::STEP, floor + BodyTuning::STEP, inside};
}

std::vector<DoorSpot> doorSpots(const IndoorMap& map) {
	std::vector<DoorSpot> spots;
	for (const IndoorDoor& d : map.doors) {
		const Sector* s = map.sector(d.sector);
		if (s == nullptr || d.edge < 0 || static_cast<size_t>(d.edge) >= s->points.size())
			spots.push_back({{}, {}, 1.f, 0.f, std::nullopt}); // an empty height range: never in reach
		else
			spots.push_back(wallSpot(*s, static_cast<size_t>(d.edge)));
	}
	return spots;
}

int doorInReach(const std::vector<DoorSpot>& doors, const Body& body, float yawDeg) {
	const PlanPoint look = lookOf(yawDeg);
	const float coneCos = std::cos(USE_CONE_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestDistance = USE_REACH;
	for (size_t i = 0; i < doors.size(); i++) {
		const DoorSpot& d = doors[i];
		if (body.feet < d.low || body.feet > d.high)
			continue;
		if (d.inside) {
			const float party = cross(d.a, d.b, body.x, body.z), side = cross(d.a, d.b, d.inside->x, d.inside->z);
			if (party * side <= 0.f)
				continue; // behind the wall, or on it
		}
		const PlanPoint q = nearestOn(d.a, d.b, body.x, body.z);
		const float dx = q.x - body.x, dz = q.z - body.z;
		const float distance = std::hypot(dx, dz);
		if (distance > bestDistance)
			continue;
		if (distance > SIDE_EPS && (dx * look.x + dz * look.z) / distance < coneCos)
			continue; // not where it looks
		best = static_cast<int>(i);
		bestDistance = distance;
	}
	return best;
}

std::optional<float> rayHitsDoor(const DoorSpot& door, float ox, float oy, float oz, float dx, float dy, float dz) {
	const float ex = door.b.x - door.a.x, ez = door.b.z - door.a.z;
	const float wx = door.a.x - ox, wz = door.a.z - oz;
	std::optional<float> t;
	if (std::hypot(ex, ez) < DOOR_LOOK_RADIUS) { // a region's door, a point: a post DOOR_LOOK_RADIUS round
		const float flat = dx * dx + dz * dz;
		if (flat < 1e-6f)
			return std::nullopt; // straight up or down
		const float along = (wx * dx + wz * dz) / flat;
		const float px = wx - dx * along, pz = wz - dz * along; // the plan line's nearest to the point
		const float miss = px * px + pz * pz;
		if (miss > DOOR_LOOK_RADIUS * DOOR_LOOK_RADIUS)
			return std::nullopt;
		t = along - std::sqrt((DOOR_LOOK_RADIUS * DOOR_LOOK_RADIUS - miss) / flat);
	} else { // a wall's line: o + d t = a + e u
		const float det = dx * ez - dz * ex;
		if (std::abs(det) < 1e-6f)
			return std::nullopt; // along the door's line
		const float u = (wx * dz - wz * dx) / det;
		if (u < 0.f || u > 1.f)
			return std::nullopt;
		t = (wx * ez - wz * ex) / det;
	}
	if (*t <= 0.f)
		return std::nullopt;
	const float y = oy + dy * *t;
	if (y < door.low || y > (door.low + door.high) / 2.f + DOOR_LOOK_HEIGHT)
		return std::nullopt;
	return t;
}

std::optional<Trip> tripThrough(const RegionDoor& door) {
	if (!door.screen.empty())
		return std::nullopt;
	Trip trip;
	trip.map = door.map;
	trip.entrance = door.entrance;
	return trip;
}

std::optional<Trip> tripThrough(const IndoorDoor& door, const std::string& here) {
	if (!door.screen.empty())
		return std::nullopt;
	Trip trip;
	trip.map = door.map;
	if (door.exit) {
		trip.fromMap = here;
		trip.fromEntrance = door.entrance;
	} else
		trip.entrance = door.entrance;
	return trip;
}

bool wayOpen(const std::string& needs, const QuestDone& done) { return needs.empty() || (done && done(needs)); }

std::optional<Trip> tripOver(const Region& region, Side side, float x, float z, float yawDeg, const QuestDone& done) {
	const RegionEdge& edge = region.text.edges[static_cast<size_t>(side)];
	if (edge.region.empty() || !wayOpen(edge.needs, done))
		return std::nullopt;
	Trip trip;
	trip.map = edge.region;
	trip.side = opposite(side);
	trip.along = side == Side::North || side == Side::South ? x : z;
	trip.yawDeg = yawDeg;
	trip.days = edge.days;
	return trip;
}

const CoachRoute* coachOn(const std::vector<CoachRoute>& routes, int weekday) {
	const auto it = std::ranges::find_if(routes, [weekday](const CoachRoute& c) { return c.runsOn(weekday); });
	return it == routes.end() ? nullptr : &*it;
}

const CoachRoute* openCoachOn(const std::vector<CoachRoute>& routes, int weekday, const QuestDone& done) {
	const CoachRoute* c = coachOn(routes, weekday);
	return c != nullptr && wayOpen(c->needs, done) ? c : nullptr;
}

Trip coachTrip(const CoachRoute& route) {
	Trip trip;
	trip.map = route.region;
	trip.stable = route.stable;
	trip.days = route.days;
	trip.fare = route.gold;
	return trip;
}

std::optional<Side> edgeAt(const Region& region, float x, float z, const QuestDone& done) {
	return sideAt(region, x, z, [&](const RegionEdge& e) { return !e.region.empty() && wayOpen(e.needs, done); });
}

std::optional<EdgeMet> EdgeWatch::update(const Region& region, float x, float z, const QuestDone& done) {
	std::optional<EdgeMet> at;
	if (const std::optional<Side> open = edgeAt(region, x, z, done))
		at = {*open, true};
	else if (const std::optional<Side> closed = sideAt(region, x, z, [](const RegionEdge&) { return true; }))
		at = {*closed, false};
	if (met_ && distanceTo(region, met_->side, x, z) >= EDGE_REARM)
		met_.reset();
	// In a corner a closed edge does not make the open one beside it ask again.
	if (!at || at == met_ || (met_ && met_->open && !at->open))
		return std::nullopt;
	met_ = at;
	return at;
}

std::optional<Body> broughtInside(const Ground& ground, const Region& region, const Body& body) {
	const WalkLimit limit = region.walkLimit();
	if (limit.contains(body.x, body.z))
		return std::nullopt;
	Body moved;
	moved.x = body.x;
	moved.z = body.z;
	limit.keepIn(moved.x, moved.z, EDGE_INSET);
	moved.feet = region.heightAt(moved.x, moved.z);
	return standNear(ground, &region, moved.x, moved.z, moved.feet).value_or(moved);
}

Trip wakeTrip(const MapHeader& header, const std::string& here) {
	return Trip{.map = header.wake.value.empty() ? mapName(here) : header.wake.value};
}

std::optional<ArrivalSpot> arrivalIn(const Region& region, const Trip& trip, std::string& error) {
	ArrivalSpot spot;
	if (trip.side) {
		const WalkLimit limit = region.walkLimit();
		spot = {trip.along, trip.along};
		switch (*trip.side) {
		case Side::North:
			spot.z = limit.north;
			break;
		case Side::South:
			spot.z = limit.south;
			break;
		case Side::West:
			spot.x = limit.west;
			break;
		case Side::East:
			spot.x = limit.east;
			break;
		}
		limit.keepIn(spot.x, spot.z, EDGE_INSET);
		spot.yawDeg = trip.yawDeg;
	} else if (!trip.fromMap.empty() || trip.byCoach()) {
		const auto door = std::ranges::find_if(region.text.doors, [&](const RegionDoor& d) {
			if (trip.byCoach())
				return d.screen == trip.stable;
			return d.map == trip.fromMap && (trip.fromEntrance.empty() || d.entrance == trip.fromEntrance);
		});
		// A stable the party built, burnt or pulled down since (plan fort-buildings): the coach stops at the region's
		// start.
		if (door == region.text.doors.end() && trip.byCoach() && !region.text.plots.empty() && region.text.start) {
			const auto& start = *region.text.start;
			spot = {start.x, start.z, region.heightAt(start.x, start.z), start.yawDeg};
			return spot;
		}
		if (door == region.text.doors.end()) {
			error = "region " + region.text.header.name.value + " has no door to " + trip.fromMap + trip.stable +
					(trip.fromEntrance.empty() ? "" : " entrance " + trip.fromEntrance);
			return std::nullopt;
		}
		const PlanPoint out = lookOf(door->yawDeg);
		spot = {door->x + out.x * OUT_OF_DOOR, door->z + out.z * OUT_OF_DOOR, 0.f, door->yawDeg};
	} else if (region.text.start)
		spot = {region.text.start->x, region.text.start->z, 0.f, region.text.start->yawDeg};
	else
		spot = {region.sizeX() / 2.f, region.sizeZ() / 2.f};
	spot.x = std::clamp(spot.x, 0.f, region.sizeX());
	spot.z = std::clamp(spot.z, 0.f, region.sizeZ());
	spot.feet = region.heightAt(spot.x, spot.z);
	return spot;
}

std::optional<ArrivalSpot> arrivalIn(const IndoorMap& map, const Trip& trip, std::string& error) {
	const Entrance* e = trip.entrance.empty() ? (map.entrances.empty() ? nullptr : &map.entrances.front())
											  : map.entrance(trip.entrance);
	if (e == nullptr) {
		error = "indoor map " + map.header.name.value + " has no entrance " + trip.entrance;
		return std::nullopt;
	}
	return ArrivalSpot{e->x, e->z, e->y, e->yawDeg};
}

std::optional<Body> standNear(const Ground& ground, const Region* region, float x, float z, float feet) {
	auto standsAt = [&](float cx, float cz) -> std::optional<Body> {
		const float from = region != nullptr ? region->heightAt(cx, cz) : feet;
		const std::optional<Footing> f = ground.footing(cx, cz, from, BodyTuning::STEP);
		if (!f)
			return std::nullopt;
		if (region != nullptr && region->text.water && *region->text.water - f->floor > BodyTuning::WADE_DEPTH)
			return std::nullopt;
		float px = cx, pz = cz;
		ground.pushOut(px, pz, f->floor, BodyTuning::STEP);
		if (std::hypot(px - cx, pz - cz) > SIDE_EPS)
			return std::nullopt;
		Body body;
		body.x = cx;
		body.z = cz;
		body.feet = f->floor;
		body.sector = f->sector;
		return body;
	};
	if (auto body = standsAt(x, z))
		return body;
	const auto rings = static_cast<int>(std::lround(SEARCH_RADIUS / SEARCH_STEP));
	for (int ring = 1; ring <= rings; ring++) {
		const float r = static_cast<float>(ring) * SEARCH_STEP;
		const int n = std::max(6, static_cast<int>(std::ceil(2.f * std::numbers::pi_v<float> * r / SEARCH_STEP)));
		for (int i = 0; i < n; i++) {
			const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(n);
			if (auto body = standsAt(x + r * std::cos(a), z + r * std::sin(a)))
				return body;
		}
	}
	return std::nullopt;
}

std::string displayName(std::string_view id) {
	std::string name(id);
	std::ranges::replace(name, '_', ' ');
	std::ranges::replace(name, '-', ' ');
	if (!name.empty())
		name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
	return name;
}

std::string buildingName(const Tables& tables, std::string_view id) {
	const BuildingRow* row = tables.building(id);
	return row != nullptr ? row->name : displayName(id);
}

std::string doorPrompt(std::string_view to, bool exit) {
	return std::format("{}: Space to {}", to, exit ? "go out" : "enter");
}

namespace {
std::filesystem::path mapPath(const std::string& dir) {
	std::filesystem::path p = std::filesystem::path(dir).lexically_normal();
	return p.has_filename() ? p : p.parent_path();
}
} // namespace

std::string mapName(const std::string& dir) { return mapPath(dir).filename().string(); }

std::string siblingMap(const std::string& dir, const std::string& name) {
	// Maps lie in groups (plan media-groups: content/maps/regions/pagirys): the nearest folder named maps holds them.
	for (std::filesystem::path p = mapPath(dir).parent_path(); p.has_filename(); p = p.parent_path())
		if (p.filename() == "maps")
			return Paths::findDir(p.string(), name);
	return (mapPath(dir).parent_path() / name).string();
}

std::string mapTitle(const MapHeader& header, const std::string& dir) {
	return header.title.value.empty() ? displayName(mapName(dir)) : header.title.value;
}

std::string mapTitle(const std::string& dir) {
	for (const std::string_view kind : {"region", "indoor"}) {
		std::ifstream in(dir + "/" + std::string(kind) + ".map");
		if (!in)
			continue;
		std::stringstream source;
		source << in.rdbuf();
		return mapTitle(readMapHeader(source.str(), kind), dir);
	}
	return displayName(mapName(dir));
}
