#include "monsters.h"
#include "collision.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <queue>

namespace {

using namespace MonsterTuning;

constexpr float GOLDEN_ANGLE = 2.39996f;
constexpr float MAX_SECONDS = 0.1f;
constexpr float EDGE = 2.f; // metres a monster keeps from the region's edge
constexpr float LOS_STEP = 1.f; // metres between the samples of a line of sight
constexpr float STANDOFF = 0.9f; // a chaser stops at this share of its reach from the party
constexpr float STUCK_SPEED = 0.05f; // a wander slower than this share of its pace has hit something: it stops

float length(float x, float z) { return std::sqrt(x * x + z * z); }
float planDistance(float ax, float az, float bx, float bz) { return length(bx - ax, bz - az); }

} // namespace

bool flees(Nerve nerve, int health, int healthMax) {
	if (nerve == Nerve::Reckless || healthMax <= 0)
		return false;
	const float share = nerve == Nerve::Wary ? FLEE_WARY : FLEE_COWARD;
	return static_cast<float>(health) < share * static_cast<float>(healthMax);
}

float yawToward(float fromX, float fromZ, float x, float z) {
	return std::atan2(-(x - fromX), -(z - fromZ)) * 180.f / std::numbers::pi_v<float>;
}

// --- WalkGrid ---

WalkGrid::WalkGrid(const Region& region, const std::vector<Obstacle>& decor)
	: width(region.width), depth(region.depth), open(static_cast<size_t>(width * depth), 0),
	  heights(static_cast<size_t>(width * depth), 0.f) {
	for (int j = 0; j < depth; j++)
		for (int i = 0; i < width; i++) {
			const float x = (static_cast<float>(i) + 0.5f) * CELL_METRES;
			const float z = (static_cast<float>(j) + 0.5f) * CELL_METRES;
			const float h = region.heightAt(x, z);
			const size_t at = (static_cast<size_t>(j) * static_cast<size_t>(width)) + static_cast<size_t>(i);
			heights[at] = h;
			const bool dry = !region.text.water || *region.text.water - h <= BodyTuning::WADE_DEPTH;
			const bool inside = i > 0 && j > 0 && i < width - 1 && j < depth - 1;
			open[at] = dry && inside ? 1 : 0;
		}
	// Plan fast-loading: each blocking box clears the cells inside it, visiting only those in its rotated footprint's
	// bounding box (not every cell against every box).
	constexpr float SLACK = 1e-3f; // metres: the bounding box is never tighter than `contains`
	for (const Obstacle& o : decor) {
		if (!o.blocks)
			continue;
		const Obstacle::Turn t = o.turn();
		float minX = o.x, maxX = o.x, minZ = o.z, maxZ = o.z;
		for (const float sx : {-1.f, 1.f})
			for (const float sz : {-1.f, 1.f}) {
				const PlanPoint w = o.world({sx * o.box.halfX, sz * o.box.halfZ});
				minX = std::min(minX, w.x);
				maxX = std::max(maxX, w.x);
				minZ = std::min(minZ, w.z);
				maxZ = std::max(maxZ, w.z);
			}
		// Cell i has its centre at (i + 0.5) * CELL_METRES.
		const int i0 = std::max(0, static_cast<int>(std::floor((minX - SLACK) / CELL_METRES - 0.5f)));
		const int i1 = std::min(width - 1, static_cast<int>(std::ceil((maxX + SLACK) / CELL_METRES - 0.5f)));
		const int j0 = std::max(0, static_cast<int>(std::floor((minZ - SLACK) / CELL_METRES - 0.5f)));
		const int j1 = std::min(depth - 1, static_cast<int>(std::ceil((maxZ + SLACK) / CELL_METRES - 0.5f)));
		for (int j = j0; j <= j1; j++)
			for (int i = i0; i <= i1; i++) {
				const size_t at = (static_cast<size_t>(j) * static_cast<size_t>(width)) + static_cast<size_t>(i);
				if (open[at] != 0 && o.contains(
										 (static_cast<float>(i) + 0.5f) * CELL_METRES,
										 (static_cast<float>(j) + 0.5f) * CELL_METRES,
										 t
									 ))
					open[at] = 0;
			}
	}
}

int WalkGrid::cellAt(float x, float z) const {
	const int i = static_cast<int>(std::floor(x / CELL_METRES));
	const int j = static_cast<int>(std::floor(z / CELL_METRES));
	return i < 0 || j < 0 || i >= width || j >= depth ? -1 : j * width + i;
}

bool WalkGrid::walkable(float x, float z) const {
	const int c = cellAt(x, z);
	return c >= 0 && open[static_cast<size_t>(c)] != 0;
}

bool WalkGrid::passes(int a, int b) const {
	if (open[static_cast<size_t>(a)] == 0 || open[static_cast<size_t>(b)] == 0)
		return false;
	const int di = std::abs(a % width - b % width), dj = std::abs(a / width - b / width);
	const float across = CELL_METRES * (di + dj == 2 ? std::numbers::sqrt2_v<float> : 1.f);
	return std::abs(heights[static_cast<size_t>(a)] - heights[static_cast<size_t>(b)]) <=
		   BodyTuning::maxGradient() * across;
}

bool WalkGrid::straight(float ax, float az, float bx, float bz) const {
	const float d = planDistance(ax, az, bx, bz);
	const int steps = std::max(1, static_cast<int>(d / (CELL_METRES * 0.5f)));
	int last = cellAt(ax, az);
	if (last < 0)
		return false;
	for (int s = 1; s <= steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		const int c = cellAt(ax + (bx - ax) * t, az + (bz - az) * t);
		if (c < 0)
			return false;
		if (c != last && !passes(last, c))
			return false;
		last = c;
	}
	return true;
}

std::vector<PlanPoint> WalkGrid::path(float fromX, float fromZ, float toX, float toZ) const {
	const int start = cellAt(fromX, fromZ), goal = cellAt(toX, toZ);
	if (start < 0 || goal < 0)
		return {};
	const auto middle = [&](int c) {
		const int column = c % width, row = c / width;
		return PlanPoint{
			(static_cast<float>(column) + 0.5f) * CELL_METRES,
			(static_cast<float>(row) + 0.5f) * CELL_METRES
		};
	};
	const auto guess = [&](int c) {
		const PlanPoint p = middle(c);
		return planDistance(p.x, p.z, toX, toZ);
	};
	std::vector<float> cost(open.size(), -1.f);
	std::vector<int> from(open.size(), -1);
	using Node = std::pair<float, int>;
	std::priority_queue<Node, std::vector<Node>, std::greater<>> todo;
	cost[static_cast<size_t>(start)] = 0.f;
	todo.emplace(guess(start), start);
	int best = start;
	for (int nodes = 0; !todo.empty() && nodes < PATH_NODES; nodes++) {
		const int c = todo.top().second;
		todo.pop();
		if (c == goal) {
			best = c;
			break;
		}
		if (guess(c) < guess(best))
			best = c;
		const int ci = c % width, cj = c / width;
		for (int dj = -1; dj <= 1; dj++)
			for (int di = -1; di <= 1; di++) {
				const int ni = ci + di, nj = cj + dj;
				if ((di == 0 && dj == 0) || ni < 0 || nj < 0 || ni >= width || nj >= depth)
					continue;
				const int n = nj * width + ni;
				// A diagonal step needs both cells beside it: it does not cut a blocked corner.
				if (!passes(c, n) ||
					(di != 0 && dj != 0 && (!passes(c, cj * width + ni) || !passes(c, nj * width + ci))))
					continue;
				const float step = CELL_METRES * (di != 0 && dj != 0 ? std::numbers::sqrt2_v<float> : 1.f);
				const float total = cost[static_cast<size_t>(c)] + step;
				float& known = cost[static_cast<size_t>(n)];
				if (known >= 0.f && known <= total)
					continue;
				known = total;
				from[static_cast<size_t>(n)] = c;
				todo.emplace(total + guess(n), n);
			}
	}
	std::vector<PlanPoint> way;
	for (int c = best; c != start && c >= 0; c = from[static_cast<size_t>(c)])
		way.push_back(c == goal ? PlanPoint{toX, toZ} : middle(c));
	return way;
}

// --- Monsters ---

Monsters::Monsters(const Region& region, const Tables& tables, const std::vector<Obstacle>& decor, std::uint64_t seed)
	: grid(region, decor) {
	Rng rng(seed);
	for (const PlacedMonster& p : region.text.monsters) {
		const MonsterRow* row = tables.monster(p.id);
		if (row == nullptr)
			continue;
		for (int i = 0; i < p.count; i++) {
			const float r = p.count == 1
								? 0.f
								: p.radius * std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(p.count));
			const float a = GOLDEN_ANGLE * static_cast<float>(i);
			Monster m;
			m.row = row;
			m.key = static_cast<int>(all.size());
			m.x = m.homeX = p.x + r * std::cos(a);
			m.z = m.homeZ = p.z + r * std::sin(a);
			m.y = region.heightAt(m.x, m.z);
			m.yawDeg = static_cast<float>((p.line * 97 + i * 61) % 360);
			m.health = row->hp;
			m.hostile = row->temper == Temper::Hostile;
			m.flyHeight = row->flies ? FLY_HEIGHT : 0.f;
			m.y += m.flyHeight;
			m.timer = static_cast<float>(rng.range(0, 30)) / 10.f;
			all.push_back(m);
		}
	}
}

float Monsters::distanceTo(const PartySpot& party, int i) const {
	const Monster& m = all[static_cast<size_t>(i)];
	return std::max(0.f, planDistance(m.x, m.z, party.x, party.z) - m.radius - BodyTuning::RADIUS);
}

bool Monsters::sees(const Region& region, int i, float x, float eye, float z) const {
	const Monster& m = all[static_cast<size_t>(i)];
	const float d = planDistance(m.x, m.z, x, z);
	if (d > m.row->sight)
		return false;
	const float from = m.y + m.row->size * 0.5f;
	const int steps = static_cast<int>(d / LOS_STEP);
	for (int s = 1; s < steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		if (region.heightAt(m.x + (x - m.x) * t, m.z + (z - m.z) * t) > from + (eye - from) * t)
			return false;
	}
	return true;
}

int Monsters::nearestInView(
	const Region& region,
	const PartySpot& party,
	float yawDeg,
	float halfDeg,
	float range
) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(halfDeg * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestD = range;
	for (size_t i = 0; i < all.size(); i++) {
		const Monster& m = all[i];
		const float dx = m.x - party.x, dz = m.z - party.z, d = length(dx, dz);
		if (!m.alive() || d - m.radius > range || d - m.radius >= bestD)
			continue;
		// Close by, any direction in front counts: its edge may be in view while its middle is not.
		const bool ahead = d < m.radius + BodyTuning::RADIUS + 0.5f || (dx * aheadX + dz * aheadZ) >= cosHalf * d;
		const float top = m.y + m.row->size * 0.5f;
		const int steps = static_cast<int>(d / LOS_STEP);
		bool clear = true;
		for (int s = 1; s < steps && clear; s++) {
			const float t = static_cast<float>(s) / static_cast<float>(steps);
			clear = region.heightAt(party.x + dx * t, party.z + dz * t) <= party.eye + (top - party.eye) * t;
		}
		if (ahead && clear) {
			best = static_cast<int>(i);
			bestD = d - m.radius;
		}
	}
	return best;
}

void Monsters::turnOn(Monster& m) {
	m.hostile = true;
	m.lost = 0.f;
	if (m.state != MonsterState::Dead)
		m.state = flees(m.row->nerve, m.health, m.row->hp) ? MonsterState::Flee : MonsterState::Chase;
}

bool Monsters::hit(const Region& region, int i, int damage) {
	Monster& m = all[static_cast<size_t>(i)];
	if (!m.alive())
		return false;
	m.health -= std::max(damage, 0);
	if (damage > 0)
		m.hurt = HURT_SECONDS;
	if (m.health <= 0) {
		kill(i);
	} else
		turnOn(m);
	// Those near that see it join: its kind turns hostile (a peaceful one's too), the hostile ones come.
	for (size_t j = 0; j < all.size(); j++) {
		Monster& o = all[j];
		if (static_cast<int>(j) == i || !o.alive() || !sees(region, static_cast<int>(j), m.x, m.y + 0.5f, m.z))
			continue;
		if (o.row->family == m.row->family || o.hostile)
			turnOn(o);
	}
	return !m.alive();
}

int Monsters::join(Monster m) {
	turnOn(m);
	all.push_back(std::move(m));
	return static_cast<int>(all.size()) - 1;
}

void Monsters::kill(int i) {
	Monster& m = all[static_cast<size_t>(i)];
	m.health = std::min(m.health, 0);
	m.state = MonsterState::Dead;
	m.timer = DIE_SECONDS;
	m.path.clear();
}

void Monsters::walk(const Ground& ground, Monster& m, float toX, float toZ, float speed, float seconds) const {
	const float dx = toX - m.x, dz = toZ - m.z, d = length(dx, dz);
	if (d < 0.01f || speed <= 0.f)
		return;
	m.yawDeg = yawToward(m.x, m.z, toX, toZ);
	if (m.row->flies) {
		const float step = std::min(d, speed * seconds);
		m.x += dx / d * step;
		m.z += dz / d * step;
		return;
	}
	Body body;
	body.x = m.x;
	body.z = m.z;
	body.feet = m.y;
	MoveInput in;
	in.forward = std::min(1.f, d / std::max(speed * seconds, 0.001f));
	in.yawDeg = m.yawDeg;
	in.speed = speed;
	moveBody(ground, body, in, seconds);
	m.x = body.x;
	m.z = body.z;
	m.y = body.feet;
}

void Monsters::think(
	const Region& region,
	Monster& m,
	const PartySpot& party,
	float seconds,
	Rng& rng,
	int i,
	std::vector<MonsterEvent>& events
) {
	const MonsterRow& row = *m.row;
	const float toParty = distanceTo(party, i);
	const bool seen = sees(region, i, party.x, party.eye, party.z);
	const bool calm = m.state == MonsterState::Idle || m.state == MonsterState::Wander || m.state == MonsterState::Home;
	if (calm) {
		const bool territorial = row.temper == Temper::Territorial && toParty <= row.reach * 2.f;
		if ((m.hostile && seen) || territorial) {
			m.state = flees(row.nerve, m.health, row.hp) ? MonsterState::Flee : MonsterState::Chase;
			m.lost = 0.f;
			m.path.clear();
			events.push_back({MonsterEvent::Kind::Noticed, i});
		}
	}
	switch (m.state) {
	case MonsterState::Chase:
	case MonsterState::Attack: {
		m.lost = seen ? 0.f : m.lost + seconds;
		const bool strayed = !m.hostile && planDistance(m.homeX, m.homeZ, party.x, party.z) >
											   row.wander + TERRITORY + row.reach * 2.f;
		if (flees(row.nerve, m.health, row.hp))
			m.state = MonsterState::Flee;
		else if (m.lost > GIVE_UP || strayed) {
			m.state = MonsterState::Home;
			m.path.clear();
		} else
			m.state = toParty <= row.reach ? MonsterState::Attack : MonsterState::Chase;
		break;
	}
	case MonsterState::Flee:
		if (planDistance(m.x, m.z, party.x, party.z) > row.sight) {
			m.state = MonsterState::Wander;
			m.homeX = m.x; // it wanders where it lost the party
			m.homeZ = m.z;
			m.timer = WANDER_PAUSE;
		}
		break;
	case MonsterState::Idle:
		m.timer -= seconds;
		if (m.timer <= 0.f && row.wander > 0.f && row.speed > 0.f) {
			for (int tries = 0; tries < 8; tries++) {
				const float a = static_cast<float>(rng.range(0, 359)) * std::numbers::pi_v<float> / 180.f;
				const float r = row.wander * static_cast<float>(rng.range(20, 100)) / 100.f;
				const float gx = m.homeX + r * std::cos(a), gz = m.homeZ + r * std::sin(a);
				if (row.flies || (grid.walkable(gx, gz) && grid.straight(m.x, m.z, gx, gz))) {
					m.goalX = gx;
					m.goalZ = gz;
					m.state = MonsterState::Wander;
					break;
				}
			}
			m.timer = WANDER_PAUSE * (1.f + static_cast<float>(rng.range(0, 100)) / 100.f);
		}
		break;
	case MonsterState::Wander:
		if (planDistance(m.x, m.z, m.goalX, m.goalZ) < 0.3f)
			m.state = MonsterState::Idle;
		break;
	case MonsterState::Home:
		if (planDistance(m.x, m.z, m.homeX, m.homeZ) < HOME_SLACK) {
			m.state = MonsterState::Idle;
			m.path.clear();
		}
		break;
	case MonsterState::Dead:
		break;
	}
}

std::vector<MonsterEvent>
Monsters::update(const Region& region, const Ground& ground, const PartySpot& party, float seconds, Rng& rng) {
	seconds = std::clamp(seconds, 0.f, MAX_SECONDS);
	std::vector<MonsterEvent> events;
	for (size_t at = 0; at < all.size(); at++) {
		Monster& m = all[at];
		const int i = static_cast<int>(at);
		m.hurt = std::max(0.f, m.hurt - seconds);
		const float ground0 = region.heightAt(m.x, m.z);
		if (!m.alive()) {
			m.timer = std::max(0.f, m.timer - seconds);
			m.y = std::max(ground0, m.y - CLIMB_SPEED * 2.f * seconds); // a flyer drops
			continue;
		}
		m.ready = std::max(0.f, m.ready - seconds);
		think(region, m, party, seconds, rng, i, events);
		const MonsterRow& row = *m.row;
		float aimHeight = FLY_HEIGHT;
		switch (m.state) {
		case MonsterState::Chase:
			m.pathAge -= seconds;
			if (grid.straight(m.x, m.z, party.x, party.z) || row.flies) {
				// It stops short of the party, inside its reach: in front of the view, not under it.
				const float dx = m.x - party.x, dz = m.z - party.z, d = std::max(length(dx, dz), 0.01f);
				const float stop = m.radius + BodyTuning::RADIUS + row.reach * STANDOFF;
				m.path.clear();
				if (d > stop)
					walk(ground, m, party.x + dx / d * stop, party.z + dz / d * stop, row.speed, seconds);
				else
					m.yawDeg = yawToward(m.x, m.z, party.x, party.z);
			} else {
				if (m.pathAge <= 0.f || m.path.empty()) {
					m.path = grid.path(m.x, m.z, party.x, party.z);
					m.pathAge = PATH_AGE;
				}
				if (!m.path.empty() && planDistance(m.x, m.z, m.path.back().x, m.path.back().z) < 0.5f)
					m.path.pop_back();
				if (!m.path.empty())
					walk(ground, m, m.path.back().x, m.path.back().z, row.speed, seconds);
			}
			if (row.flies && distanceTo(party, i) < row.reach * 3.f && m.ready <= 0.f)
				aimHeight = party.feet - ground0 + SWOOP_HEIGHT;
			break;
		case MonsterState::Attack: {
			m.yawDeg = yawToward(m.x, m.z, party.x, party.z);
			const float swoop = party.feet + SWOOP_HEIGHT;
			if (row.flies && m.ready <= 0.f)
				aimHeight = swoop - ground0;
			const bool down = !row.flies || std::abs(m.y - swoop) < 0.5f;
			if (m.ready <= 0.f && down) {
				events.push_back({MonsterEvent::Kind::Bite, i});
				m.ready = m.recovery;
			}
			break;
		}
		case MonsterState::Flee: {
			const float dx = m.x - party.x, dz = m.z - party.z, d = std::max(length(dx, dz), 0.01f);
			float gx = m.x + dx / d * FLEE_STEP, gz = m.z + dz / d * FLEE_STEP;
			if (!row.flies && !grid.straight(m.x, m.z, gx, gz)) { // cornered: sideways
				gx = m.x - dz / d * FLEE_STEP;
				gz = m.z + dx / d * FLEE_STEP;
			}
			walk(ground, m, gx, gz, row.speed, seconds);
			break;
		}
		case MonsterState::Wander: {
			const float x0 = m.x, z0 = m.z, pace = row.speed * WANDER_PACE;
			walk(ground, m, m.goalX, m.goalZ, pace, seconds);
			if (seconds > 0.f && planDistance(x0, z0, m.x, m.z) < pace * seconds * STUCK_SPEED)
				m.state = MonsterState::Idle;
			break;
		}
		case MonsterState::Home:
			m.pathAge -= seconds;
			if (m.path.empty() && !row.flies && !grid.straight(m.x, m.z, m.homeX, m.homeZ) && m.pathAge <= 0.f) {
				m.path = grid.path(m.x, m.z, m.homeX, m.homeZ);
				m.pathAge = PATH_AGE * 4.f;
			}
			if (!m.path.empty() && planDistance(m.x, m.z, m.path.back().x, m.path.back().z) < 0.5f)
				m.path.pop_back();
			if (!m.path.empty())
				walk(ground, m, m.path.back().x, m.path.back().z, row.speed * WANDER_PACE * 1.5f, seconds);
			else
				walk(ground, m, m.homeX, m.homeZ, row.speed * WANDER_PACE * 1.5f, seconds);
			break;
		case MonsterState::Idle:
		case MonsterState::Dead:
			break;
		}
		m.x = std::clamp(m.x, EDGE, region.sizeX() - EDGE);
		m.z = std::clamp(m.z, EDGE, region.sizeZ() - EDGE);
		if (row.flies) {
			const float ground1 = region.heightAt(m.x, m.z);
			const float height = m.y - ground1;
			const float step = CLIMB_SPEED * seconds;
			m.y = ground1 + std::clamp(aimHeight, height - step, height + step);
			m.y = std::max(m.y, ground1 + 0.3f);
		}
	}
	// The living ones keep out of each other and out of the party (circles in plan).
	for (size_t a = 0; a < all.size(); a++) {
		Monster& m = all[a];
		if (!m.alive() || m.row->flies)
			continue;
		const float dx = m.x - party.x, dz = m.z - party.z, d = length(dx, dz);
		const float apart = m.radius + BodyTuning::RADIUS;
		if (d < apart && d > 0.001f) {
			m.x = party.x + dx / d * apart;
			m.z = party.z + dz / d * apart;
		}
		for (size_t b = a + 1; b < all.size(); b++) {
			Monster& o = all[b];
			if (!o.alive() || o.row->flies)
				continue;
			const float ex = o.x - m.x, ez = o.z - m.z, e = length(ex, ez), want = (m.radius + o.radius) * 0.8f;
			if (e < want && e > 0.001f) {
				const float push = (want - e) / 2.f;
				m.x -= ex / e * push;
				m.z -= ez / e * push;
				o.x += ex / e * push;
				o.z += ez / e * push;
			}
		}
	}
	return events;
}
