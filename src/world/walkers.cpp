#include "walkers.h"

#include "body.h"
#include "people_row.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <numbers>

using namespace WalkerTuning;

namespace {

constexpr float MAX_SECONDS = 0.1f;
constexpr float EDGE = 2.f; // metres a walker keeps from the region's edge
constexpr float STUCK_SHARE = 0.1f; // a step shorter than this share of the one it wanted: it pushes at something
constexpr float DEG = std::numbers::pi_v<float> / 180.f;

float planDistance(float ax, float az, float bx, float bz) { return std::hypot(bx - ax, bz - az); }

// The angle from a to b, -180 to 180.
float angleTo(float a, float b) { return std::remainder(b - a, 360.f); }

} // namespace

Walkers::Walkers(const Region& region, const Tables& tables, const std::vector<Obstacle>& decor, std::uint64_t seed)
	: grid(region, decor), rng(seed) {
	std::map<std::string, int> ordinals;
	for (const PlacedWalker& p : region.text.walkers) {
		const NpcRow* row = tables.npc(p.id);
		if (row == nullptr || row->model.empty())
			continue;
		Walker w;
		w.row = row;
		w.key = lineKey(ordinals, row->id, "");
		w.x = w.homeX = w.goalX = p.x;
		w.z = w.homeZ = w.goalZ = p.z;
		w.y = region.heightAt(w.x, w.z);
		w.radius = p.radius;
		if (!p.path.empty()) {
			w.points.push_back({p.x, p.z});
			for (const auto& [x, z] : p.path)
				w.points.push_back({x, z});
		}
		w.watch = p.yaw;
		w.yawDeg = p.yaw.value_or(static_cast<float>((p.line * 97) % 360));
		w.timer = static_cast<float>(rng.range(0, 30)) / 10.f;
		all.push_back(w);
	}
}

bool Walkers::arrange(
	const Region& region,
	const std::function<bool(const std::string&)>& away,
	const std::vector<Settled>& settled
) {
	if (over_)
		return false;
	const auto stays = [&](const Walker& w) { return std::ranges::contains(settled, w.row, &Settled::row); };
	bool changed = std::erase_if(all, [&](const Walker& w) { return w.settled && !stays(w); }) > 0;
	for (size_t i = all.size(); i-- > 0;) {
		if (all[i].settled || (!stays(all[i]) && !away(all[i].row->id)))
			continue;
		Walker w = all[i]; // home, where it waits to be back
		w.x = w.goalX = w.homeX;
		w.z = w.goalZ = w.homeZ;
		w.y = region.heightAt(w.x, w.z);
		w.next = 0;
		w.step = 1;
		w.route.clear();
		w.state = WalkerState::Stand;
		w.timer = PAUSE;
		away_.push_back(std::move(w));
		all.erase(all.begin() + static_cast<std::ptrdiff_t>(i));
		changed = true;
	}
	for (size_t i = away_.size(); i-- > 0;) {
		if (stays(away_[i]) || away(away_[i].row->id))
			continue;
		all.push_back(std::move(away_[i]));
		away_.erase(away_.begin() + static_cast<std::ptrdiff_t>(i));
		changed = true;
	}
	for (const Settled& s : settled) {
		if (std::ranges::any_of(all, [&](const Walker& w) { return w.settled && w.row == s.row; }))
			continue;
		Walker w;
		w.row = s.row;
		w.key = s.row->id + "@settled";
		w.x = w.homeX = w.goalX = s.x;
		w.z = w.homeZ = w.goalZ = s.z;
		w.y = region.heightAt(w.x, w.z);
		w.settled = true;
		all.push_back(std::move(w));
		changed = true;
	}
	return changed;
}

void Walkers::clear() {
	all.clear();
	away_.clear();
	over_ = true;
}

void Walkers::pickGoal(Walker& w) {
	w.route.clear();
	if (!w.points.empty()) {
		const auto n = static_cast<int>(w.points.size());
		if (w.next + w.step < 0 || w.next + w.step >= n)
			w.step = -w.step; // back the other way at an end
		w.next = std::clamp(w.next + w.step, 0, n - 1);
		w.goalX = w.points[static_cast<size_t>(w.next)].x;
		w.goalZ = w.points[static_cast<size_t>(w.next)].z;
	} else if (w.radius > 0.f) {
		bool found = false;
		for (int tries = 0; tries < 8 && !found; tries++) {
			const float a = static_cast<float>(rng.range(0, 359)) * DEG;
			const float r = w.radius * static_cast<float>(rng.range(20, 100)) / 100.f;
			const float gx = w.homeX + r * std::cos(a), gz = w.homeZ + r * std::sin(a);
			if (grid.walkable(gx, gz)) {
				w.goalX = gx;
				w.goalZ = gz;
				found = true;
			}
		}
		if (!found)
			return;
	} else
		return; // stays at its place
	if (!grid.straight(w.x, w.z, w.goalX, w.goalZ)) {
		w.route = grid.path(w.x, w.z, w.goalX, w.goalZ);
		if (w.route.empty())
			return; // no way there: it stands and picks again
		if (!WalkGrid::reaches(w.route, {w.goalX, w.goalZ})) { // plan creatures-fences: shut off by a fence
			if (w.points.empty()) {
				w.route.clear();
				return;
			}
			w.goalX = w.route.front().x; // along its path: as near as it comes
			w.goalZ = w.route.front().z;
		}
	}
	w.stuck = 0.f;
	w.state = WalkerState::Walk;
}

bool Walkers::blocked(size_t i, float aheadX, float aheadZ, const PartySpot& party) const {
	const Walker& w = all[i];
	// Something within KEEP_OFF of its edge, in front of it (the way it walks): the party, another walker.
	auto inWay = [&](float x, float z, float radius) {
		const float dx = x - w.x, dz = z - w.z, d = std::hypot(dx, dz);
		return d < RADIUS + radius + KEEP_OFF && dx * aheadX + dz * aheadZ > 0.f;
	};
	if (inWay(party.x, party.z, BodyTuning::RADIUS))
		return true;
	for (size_t o = 0; o < all.size(); o++)
		if (o != i && inWay(all[o].x, all[o].z, RADIUS))
			return true;
	return false;
}

void Walkers::update(const Region& region, const Ground& ground, const PartySpot& party, float seconds) {
	seconds = std::clamp(seconds, 0.f, MAX_SECONDS);
	for (size_t i = 0; i < all.size(); i++) {
		Walker& w = all[i];
		if (w.state == WalkerState::Stand) {
			// Its watch again once the party it talked to has gone.
			if (w.watch && planDistance(w.x, w.z, party.x, party.z) > TALK_REACH * 2.f)
				w.yawDeg += std::clamp(angleTo(w.yawDeg, *w.watch), -TURN_SPEED * seconds, TURN_SPEED * seconds);
			w.timer -= seconds;
			if (w.timer <= 0.f) {
				w.timer = PAUSE * (1.f + static_cast<float>(rng.range(0, 100)) / 100.f);
				pickGoal(w);
			}
			continue;
		}
		if (!w.route.empty() && planDistance(w.x, w.z, w.route.back().x, w.route.back().z) < ARRIVED * 2.f)
			w.route.pop_back();
		const float toX = w.route.empty() ? w.goalX : w.route.back().x;
		const float toZ = w.route.empty() ? w.goalZ : w.route.back().z;
		const float d = planDistance(w.x, w.z, toX, toZ);
		if (w.route.empty() && d < ARRIVED) {
			w.state = WalkerState::Stand;
			w.timer = PAUSE * (1.f + static_cast<float>(rng.range(0, 100)) / 100.f);
			continue;
		}
		const float aheadX = (toX - w.x) / std::max(d, 0.001f), aheadZ = (toZ - w.z) / std::max(d, 0.001f);
		if (blocked(i, aheadX, aheadZ, party)) {
			if (w.state != WalkerState::Wait)
				w.timer = 0.f;
			w.state = WalkerState::Wait;
			w.timer += seconds;
			if (w.timer >= WAIT_LIMIT) { // the way stays shut: stand, then another goal
				w.state = WalkerState::Stand;
				w.timer = PAUSE / 2.f;
				w.route.clear();
			}
			continue;
		}
		w.state = WalkerState::Walk;
		// Turn towards the way, then walk it (a sharp turn on the spot first).
		const float want = yawToward(w.x, w.z, toX, toZ);
		const float turn = angleTo(w.yawDeg, want), most = TURN_SPEED * seconds;
		w.yawDeg += std::clamp(turn, -most, most);
		if (std::abs(turn) > 60.f)
			continue;
		Body body;
		body.x = w.x;
		body.z = w.z;
		body.feet = w.y;
		MoveInput in;
		in.forward = std::min(1.f, d / std::max(w.row->speed * seconds, 0.001f));
		in.yawDeg = want;
		in.speed = w.row->speed;
		moveBody(ground, body, in, seconds);
		w.stuck = planDistance(w.x, w.z, body.x, body.z) < in.forward * in.speed * seconds * STUCK_SHARE
					  ? w.stuck + seconds
					  : 0.f;
		if (w.stuck > STUCK_LIMIT) {
			w.state = WalkerState::Stand;
			w.timer = PAUSE;
			w.route.clear();
		}
		w.x = std::clamp(body.x, EDGE, region.sizeX() - EDGE);
		w.z = std::clamp(body.z, EDGE, region.sizeZ() - EDGE);
		w.y = body.feet;
	}
}

void Walkers::talkTo(int i, const PartySpot& party) {
	Walker& w = all[static_cast<size_t>(i)];
	w.yawDeg = yawToward(w.x, w.z, party.x, party.z);
	if (w.state != WalkerState::Stand) { // it goes on to its goal once the talk ends
		w.state = WalkerState::Wait;
		w.timer = 0.f;
	}
}

int Walkers::inReach(const PartySpot& party, float yawDeg) const {
	return inView(party, yawDeg, TALK_REACH, TALK_HALF_DEG, nullptr);
}

int Walkers::inView(const PartySpot& party, float yawDeg, float reach, float halfDeg, float* distanceOut) const {
	const float lookX = -std::sin(yawDeg * DEG), lookZ = -std::cos(yawDeg * DEG);
	const float coneCos = std::cos(halfDeg * DEG);
	int best = -1;
	float bestDistance = reach;
	for (size_t i = 0; i < all.size(); i++) {
		const Walker& w = all[i];
		const float dx = w.x - party.x, dz = w.z - party.z, centre = std::hypot(dx, dz);
		const float distance = std::max(0.f, centre - RADIUS - BodyTuning::RADIUS);
		if (distance > bestDistance)
			continue;
		if (centre > 0.01f && (dx * lookX + dz * lookZ) / centre < coneCos)
			continue;
		best = static_cast<int>(i);
		bestDistance = distance;
	}
	if (distanceOut != nullptr)
		*distanceOut = bestDistance;
	return best;
}

void Walkers::addObstacles(std::vector<Obstacle>& out) const {
	for (const Walker& w : all) {
		const CollisionBox box{RADIUS, RADIUS, 0.f, 0.f, w.row->size};
		out.push_back({box, w.x, w.y, w.z, 0.f, true, false});
	}
}
