#include "collision.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace {

using namespace BodyTuning;

constexpr float EPS = 1e-3f;
constexpr int PUSH_ROUNDS = 4; // two boxes, or a box against a wall, push in turn

// A box is a wall for the body when its top is out of reach (a monster's: above the feet) and the body's height
// overlaps it.
bool walls(const Obstacle& o, float feet, float reach) {
	return o.blocks && o.top() > feet + (o.floor ? reach : EPS) && o.y < feet + HEIGHT - EPS;
}

} // namespace

CollisionBox boxOfExtents(float minX, float maxX, float minZ, float maxZ, float maxY, float scale) {
	return {
		(maxX - minX) / 2.f * scale,
		(maxZ - minZ) / 2.f * scale,
		(maxX + minX) / 2.f * scale,
		(maxZ + minZ) / 2.f * scale,
		std::max(0.f, maxY) * scale
	};
}

Obstacle::Turn Obstacle::turn() const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	return {std::cos(yaw), std::sin(yaw)};
}

PlanPoint Obstacle::local(float px, float pz, Turn t) const {
	const float dx = px - x, dz = pz - z;
	return {dx * t.c - dz * t.s - box.offX, dx * t.s + dz * t.c - box.offZ};
}

PlanPoint Obstacle::local(float px, float pz) const { return local(px, pz, turn()); }

PlanPoint Obstacle::world(PlanPoint p) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float c = std::cos(yaw), s = std::sin(yaw);
	const float mx = p.x + box.offX, mz = p.z + box.offZ;
	return {x + mx * c + mz * s, z - mx * s + mz * c};
}

bool Obstacle::contains(float px, float pz, Turn t) const {
	const PlanPoint p = local(px, pz, t);
	return std::abs(p.x) < box.halfX && std::abs(p.z) < box.halfZ;
}

bool Obstacle::contains(float px, float pz) const { return contains(px, pz, turn()); }

std::optional<float> Obstacle::rayHit(float ox, float oy, float oz, float dx, float dy, float dz) const {
	const Turn t = turn();
	const PlanPoint o = local(ox, oz, t);
	const std::array<float, 3> start = {o.x, oy - y, o.z};
	const std::array<float, 3> dir = {dx * t.c - dz * t.s, dy, dx * t.s + dz * t.c};
	const std::array<float, 3> low = {-box.halfX, 0.f, -box.halfZ}, high = {box.halfX, box.height, box.halfZ};
	float enter = 0.f, leave = std::numeric_limits<float>::max();
	for (size_t a = 0; a < 3; a++) { // the slabs, one axis at a time
		if (std::abs(dir[a]) < 1e-6f) {
			if (start[a] < low[a] || start[a] > high[a])
				return std::nullopt;
			continue;
		}
		float t0 = (low[a] - start[a]) / dir[a], t1 = (high[a] - start[a]) / dir[a];
		if (t0 > t1)
			std::swap(t0, t1);
		enter = std::max(enter, t0);
		leave = std::min(leave, t1);
		if (enter > leave)
			return std::nullopt;
	}
	return enter;
}

std::optional<PlanPoint> Obstacle::pushCircle(float px, float pz, float radius) const {
	const PlanPoint p = local(px, pz);
	const PlanPoint q{std::clamp(p.x, -box.halfX, box.halfX), std::clamp(p.z, -box.halfZ, box.halfZ)};
	const float dx = p.x - q.x, dz = p.z - q.z;
	const float d = std::sqrt(dx * dx + dz * dz);
	if (d >= radius - EPS)
		return std::nullopt;
	if (d > 1e-6f)
		return world({q.x + dx / d * radius, q.z + dz / d * radius});
	// The centre inside: out through the nearest face.
	const float sx = p.x < 0.f ? -1.f : 1.f, sz = p.z < 0.f ? -1.f : 1.f;
	if (box.halfX - std::abs(p.x) < box.halfZ - std::abs(p.z))
		return world({sx * (box.halfX + radius), p.z});
	return world({p.x, sz * (box.halfZ + radius)});
}

std::optional<Footing> ObstacleGround::footing(float x, float z, float feet, float reach) const {
	std::optional<Footing> under = base.footing(x, z, feet, reach);
	if (!under)
		return std::nullopt;
	for (const Obstacle& o : obstacles) {
		if (!o.blocks || !o.contains(x, z))
			continue;
		if (walls(o, feet, reach))
			return std::nullopt; // the centre in a box it cannot stand on
		if (o.floor && o.top() <= feet + reach && o.top() > under->floor && under->ceiling - o.top() >= HEIGHT - EPS)
			under->floor = o.top();
	}
	return under;
}

void ObstacleGround::pushOut(float& x, float& z, float feet, float reach) const {
	for (int round = 0; round < PUSH_ROUNDS; round++) {
		base.pushOut(x, z, feet, reach);
		bool pushed = false;
		for (const Obstacle& o : obstacles) {
			if (!walls(o, feet, reach))
				continue;
			if (const std::optional<PlanPoint> out = o.pushCircle(x, z, RADIUS)) {
				x = out->x;
				z = out->z;
				pushed = true;
			}
		}
		if (!pushed)
			return;
	}
}
