#include "movement.h"
#include "decor_row.h"
#include "tables.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace {

using namespace BodyTuning;

constexpr float MAX_SECONDS = 0.1f; // the longest update that counts
constexpr float SUBSTEP = 0.2f; // metres: a move goes in steps no longer, so it cannot pass through a wall
constexpr float ACROSS = 0.02f; // how far past an edge its far side is tried
constexpr float EPS = 1e-3f;
constexpr int PUSH_ROUNDS = 4; // a corner pushes from two walls in turn
constexpr float SLOPE_PROBE = 0.5f; // metres either side, for the ground's gradient
constexpr float WADE_TREAD = 0.1f; // water this deep sounds as wading

float length(float x, float z) { return std::sqrt(x * x + z * z); }

// The closest point to (x, z) on the segment from a to b.
PlanPoint closestOnSegment(PlanPoint a, PlanPoint b, float x, float z) {
	const float dx = b.x - a.x, dz = b.z - a.z;
	const float len2 = dx * dx + dz * dz;
	const float t = len2 > 0.f ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / len2, 0.f, 1.f) : 0.f;
	return {a.x + t * dx, a.z + t * dz};
}

// The highest floor of the footings, or `here` none.
std::optional<Footing> higher(const std::optional<Footing>& best, const Footing& here) {
	return !best || here.floor > best->floor ? std::optional<Footing>(here) : best;
}

// Sector i's floor under (x, z) as a footing (IndoorGround::footing's rules); none where the body fits not on it.
std::optional<Footing> footingIn(const Sector& s, size_t i, float x, float z, float feet, float reach) {
	if (s.points.size() < 3 || !s.contains(x, z))
		return std::nullopt;
	const float floor = s.floorAt(x, z), ceiling = s.ceilingAt(x, z);
	if (floor > feet + reach || ceiling - std::max(floor, feet) < HEIGHT - EPS)
		return std::nullopt;
	if (floor > feet + EPS && length(s.floor.dx, s.floor.dz) > maxGradient())
		return std::nullopt;
	return Footing{floor, ceiling, static_cast<int>(i)};
}

// Whether the body with its feet at `feet` is in sector s at (x, z): inside it in plan, its floor within reach and its
// ceiling above the feet (not a gallery over it, nor a hall under it).
bool inSector(const Sector& s, float x, float z, float feet, float reach) {
	return s.contains(x, z) && s.floorAt(x, z) <= feet + reach && s.ceilingAt(x, z) > feet + EPS;
}

// Moves the centre by (dx, dz): out of the walls, sliding where the ground asks; true when it moved. A move with no
// footing at its end, slid or not, does not happen.
bool moveAcross(const Ground& ground, Body& body, float dx, float dz, float reach) {
	auto tryTo = [&](float mx, float mz) {
		float x = body.x + mx, z = body.z + mz;
		ground.pushOut(x, z, body.feet, reach);
		if (!ground.footing(x, z, body.feet, reach))
			return false;
		body.x = x;
		body.z = z;
		return true;
	};
	if (tryTo(dx, dz))
		return true;
	const std::optional<PlanPoint> against = ground.slideAgainst(body.x + dx, body.z + dz);
	if (!against)
		return false;
	const float along = dx * against->x + dz * against->z;
	return tryTo(dx - along * against->x, dz - along * against->z);
}

// The feet after the move: on the floor (a step up, a step down), or falling, and the landing. The fall's top and
// the ceiling stop it rising.
void followFloor(const Ground& ground, Body& body, float seconds, MoveEvents& events) {
	const std::optional<Footing> under = ground.footing(body.x, body.z, body.feet, body.grounded ? STEP : AIR_STEP);
	if (!under)
		return; // nowhere to stand: it stays where it is (a start in a wall)
	body.sector = under->sector;
	if (body.grounded) {
		if (under->floor >= body.feet - STEP) {
			body.feet = under->floor;
			return;
		}
		body.grounded = false; // walked off an edge: on at its walking speed, falling
		body.vy = 0.f;
		body.fallTop = body.feet;
	}
	body.vy -= GRAVITY * seconds;
	body.feet += body.vy * seconds;
	if (body.feet + HEIGHT > under->ceiling) {
		body.feet = under->ceiling - HEIGHT;
		body.vy = std::min(body.vy, 0.f);
	}
	body.fallTop = std::max(body.fallTop, body.feet);
	if (body.feet <= under->floor) {
		events.landed = body.fallTop - under->floor;
		body.feet = under->floor;
		body.grounded = true;
		body.vx = body.vy = body.vz = 0.f;
	}
}

} // namespace

std::optional<Footing> OutdoorGround::footing(float x, float z, float feet, float reach) const {
	const WalkLimit limit = region.walkLimit(); // plan region-borders
	constexpr float NEAR = RADIUS - EPS;
	if (x < limit.west + NEAR || z < limit.north + NEAR || x > limit.east - NEAR || z > limit.south - NEAR)
		return std::nullopt;
	const float floor = region.heightAt(x, z);
	if (waterWalk && region.text.water && *region.text.water - WATER_SINK > floor) { // plan water-walk
		const float surface = *region.text.water - WATER_SINK;
		return surface > feet + reach ? std::nullopt
									  : std::optional(Footing{surface, std::numeric_limits<float>::max(), -1});
	}
	if (floor > feet + reach)
		return std::nullopt;
	if (floor > feet + EPS) {
		const PlanPoint g = gradient(x, z);
		if (length(g.x, g.z) > maxGradient())
			return std::nullopt; // too steep to walk up
	}
	if (region.text.water && *region.text.water - floor > WADE_DEPTH && floor < feet - EPS)
		return std::nullopt; // deeper water than here, and too deep to wade
	return Footing{floor, std::numeric_limits<float>::max(), -1};
}

void OutdoorGround::pushOut(float& x, float& z, float /*feet*/, float /*reach*/) const {
	region.walkLimit().keepIn(x, z, RADIUS);
}

PlanPoint OutdoorGround::gradient(float x, float z) const {
	return {
		(region.heightAt(x + SLOPE_PROBE, z) - region.heightAt(x - SLOPE_PROBE, z)) / (2.f * SLOPE_PROBE),
		(region.heightAt(x, z + SLOPE_PROBE) - region.heightAt(x, z - SLOPE_PROBE)) / (2.f * SLOPE_PROBE)
	};
}

std::optional<PlanPoint> OutdoorGround::slideAgainst(float x, float z) const {
	const PlanPoint g = gradient(x, z);
	const float len = length(g.x, g.z);
	if (len < EPS)
		return std::nullopt;
	return PlanPoint{g.x / len, g.z / len};
}

std::optional<Footing> IndoorGround::footing(float x, float z, float feet, float reach) const {
	std::optional<Footing> best;
	for (size_t i = 0; i < map.sectors.size(); i++)
		if (const std::optional<Footing> here = footingIn(map.sectors[i], i, x, z, feet, reach))
			best = higher(best, *here);
	return best;
}

bool IndoorGround::openThrough(const Sector& s, size_t e, float x, float z, float feet, float reach) const {
	for (size_t t = 0; t < map.sectors.size(); t++)
		if (&map.sectors[t] != &s && s.joinsAt(e, map.sectors[t]) && footingIn(map.sectors[t], t, x, z, feet, reach))
			return true;
	return false;
}

void IndoorGround::pushOut(float& x, float& z, float feet, float reach) const {
	for (int round = 0; round < PUSH_ROUNDS; round++) {
		bool pushed = false;
		for (const Sector& s : map.sectors)
			for (size_t e = 0; e < s.points.size(); e++) {
				const PlanPoint a = s.points[e], b = s.edgeEnd(e);
				if (std::max(a.x, b.x) < x - RADIUS || std::min(a.x, b.x) > x + RADIUS ||
					std::max(a.z, b.z) < z - RADIUS || std::min(a.z, b.z) > z + RADIUS)
					continue;
				const PlanPoint p = closestOnSegment(a, b, x, z);
				const float d = length(x - p.x, z - p.z);
				if (d >= RADIUS - EPS || d < 1e-6f)
					continue;
				const float ux = (x - p.x) / d, uz = (z - p.z) / d; // from the edge to the centre
				if (!inSector(s, p.x + ux * ACROSS, p.z + uz * ACROSS, feet, reach))
					continue; // the body is not in s on this side: the sector it is in has the wall
				if (openThrough(s, e, p.x - ux * ACROSS, p.z - uz * ACROSS, feet, reach))
					continue; // its far side has room: no wall here
				x = p.x + ux * RADIUS;
				z = p.z + uz * RADIUS;
				pushed = true;
			}
		if (!pushed)
			return;
	}
}

MoveEvents moveBody(const Ground& ground, Body& body, const MoveInput& input, float seconds) {
	MoveEvents events;
	seconds = std::clamp(seconds, 0.f, MAX_SECONDS);
	if (body.grounded) {
		const float yaw = input.yawDeg * std::numbers::pi_v<float> / 180.f;
		float forward = input.forward, strafe = input.strafe;
		if (const float len = length(forward, strafe); len > 1.f) {
			forward /= len;
			strafe /= len;
		}
		const float speed = input.speed > 0.f ? input.speed : input.run ? RUN_SPEED : WALK_SPEED;
		body.vx = (-std::sin(yaw) * forward + std::cos(yaw) * strafe) * speed;
		body.vz = (-std::cos(yaw) * forward - std::sin(yaw) * strafe) * speed;
		if (input.jump) {
			if (const float across = length(body.vx, body.vz); across > JUMP_SPEED_ACROSS) {
				body.vx *= JUMP_SPEED_ACROSS / across;
				body.vz *= JUMP_SPEED_ACROSS / across;
			}
			body.vy = JUMP_SPEED_UP;
			body.grounded = false;
			body.fallTop = body.feet;
			events.jumped = true;
		}
	}
	const float distance = length(body.vx, body.vz) * seconds;
	const int steps = std::max(1, static_cast<int>(std::ceil(distance / SUBSTEP)));
	const float part = seconds / static_cast<float>(steps);
	for (int i = 0; i < steps; i++) {
		const bool wasGrounded = body.grounded;
		const float x = body.x, z = body.z;
		moveAcross(ground, body, body.vx * part, body.vz * part, body.grounded ? STEP : AIR_STEP);
		followFloor(ground, body, part, events);
		if (wasGrounded && body.grounded) {
			body.toStride -= length(body.x - x, body.z - z);
			if (body.toStride <= 0.f) {
				events.footsteps++;
				body.toStride += STRIDE;
			}
		}
	}
	if (body.grounded)
		body.vx = body.vz = 0.f;
	return events;
}

std::optional<Body> placeBody(const Ground& ground, float x, float z, float feet) {
	const std::optional<Footing> under = ground.footing(x, z, feet, STEP);
	if (!under)
		return std::nullopt;
	Body body;
	body.x = x;
	body.z = z;
	body.feet = under->floor;
	body.sector = under->sector;
	return body;
}

Tread treadOutdoors(const Region& region, const Body& body) {
	const bool water = region.text.water && *region.text.water - body.feet > WADE_TREAD;
	return {region.surfaceAt(body.x, body.z), water};
}

Tread treadIndoors(const IndoorMap& map, const Tables& tables, const Body& body) {
	if (body.sector < 0 || static_cast<size_t>(body.sector) >= map.sectors.size())
		return {SurfaceKind::Rock, false};
	const bool water = map.water && *map.water - body.feet > WADE_TREAD; // plan bog-cave
	const Sector& s = map.sectors[static_cast<size_t>(body.sector)];
	const TextureRow* row = tables.texture(s.floorTexture.empty() ? map.floorTexture : s.floorTexture);
	return {row != nullptr ? row->surface : SurfaceKind::Rock, water};
}
