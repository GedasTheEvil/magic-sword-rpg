#include "monsters.h"
#include "collision.h"
#include "map_lines.h"
#include "monster_row.h"
#include "rule_names.h"
#include "tables.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <string>

namespace {

using namespace MonsterTuning;

constexpr float GOLDEN_ANGLE = 2.39996f;
constexpr float MAX_SECONDS = 0.1f;
constexpr float EDGE = 2.f; // metres a monster keeps from the region's edge
constexpr float LOS_STEP = 1.f; // metres between the samples of a line of sight
constexpr float INDOOR_LOS_STEP = 0.25f; // indoors (plan bat-cave): finer, a corner's wall is thin
constexpr float WAY_REACHED = 0.5f; // metres from a point of its way it goes on to the next
constexpr float WAY_GAIN = 0.05f; // metres nearer to it count as coming on
constexpr int FLEE_WAYS = 16; // the directions a cornered one tries
constexpr float SHOVE_SECONDS = 0.1f; // a push apart is one update of the movement
constexpr float STANDOFF = 0.9f; // a chaser stops at this share of its reach from the party
constexpr float STUCK_SPEED = 0.05f; // a wander slower than this share of its pace has hit something: it stops

float length(float x, float z) { return std::sqrt(x * x + z * z); }
float planDistance(float ax, float az, float bx, float bz) { return length(bx - ax, bz - az); }

// Metres over the ground a flyer keeps: a ghost its hover, over the water where there is some (plan bog-dead).
float cruiseHeight(const MonsterGround& world, const MonsterRow& row, float ground) {
	return row.hover > 0.f ? world.waterOver(ground) + row.hover : FLY_HEIGHT;
}

// Whether it runs from its wounds: an animal below half its health, whatever its row's nerve (plan animals-fight-back).
bool flinches(const Monster& m) {
	return flees(m.row->temper == Temper::Timid ? Nerve::Coward : m.row->nerve, m.health, m.row->hp);
}

// Whether it looks for enemies among the monsters (plan monsters-fight-monsters).
bool hunts(const Monster& m) { return m.fightsFor > 0.f || !m.row->enemies.empty(); }

// After its foe, the party or a monster, or at it.
bool after(const Monster& m) {
	return m.state == MonsterState::Chase || m.state == MonsterState::Attack || m.state == MonsterState::Shoot;
}

// Metres a second it wanders at: its row's `walk` (plan forest-wildlife), else a share of its speed.
float wanderPace(const MonsterRow& row) { return row.walk > 0.f ? row.walk : row.speed * WANDER_PACE; }

} // namespace

Spot spotOf(const Monster& m) {
	return {.x = m.x, .feet = m.y, .z = m.z, .eye = m.y + m.row->size * 0.5f, .unseen = false, .radius = m.radius};
}

bool flees(Nerve nerve, int health, int healthMax) {
	if (nerve == Nerve::Reckless || healthMax <= 0)
		return false;
	const float share = nerve == Nerve::Wary ? FLEE_WARY : FLEE_COWARD;
	return static_cast<float>(health) < share * static_cast<float>(healthMax);
}

float yawToward(float fromX, float fromZ, float x, float z) {
	return std::atan2(-(x - fromX), -(z - fromZ)) * 180.f / std::numbers::pi_v<float>;
}

// --- MonsterGround ---

const std::vector<PlacedMonster>& MonsterGround::placed() const {
	static const std::vector<PlacedMonster> NONE;
	return region_ != nullptr ? region_->text.monsters : indoor_ != nullptr ? indoor_->monsters : NONE;
}

std::optional<float> MonsterGround::floorUnder(float x, float y, float z) const {
	if (region_ != nullptr)
		return region_->heightAt(x, z);
	if (indoor_ == nullptr)
		return std::nullopt;
	const int s = indoor_->sectorUnder(x, y, z, BodyTuning::STEP);
	if (s < 0)
		return std::nullopt;
	return indoor_->sectors[static_cast<size_t>(s)].floorAt(x, z);
}

float MonsterGround::ceilingAt(float x, float floor, float z) const {
	if (indoor_ != nullptr)
		if (const int s = indoor_->sectorHolding(x, floor + 0.01f, z); s >= 0)
			return indoor_->sectors[static_cast<size_t>(s)].ceilingAt(x, z);
	return std::numeric_limits<float>::max();
}

bool MonsterGround::openLine(float ax, float ay, float az, float bx, float by, float bz) const {
	const float d = planDistance(ax, az, bx, bz);
	if (region_ != nullptr) {
		const int steps = static_cast<int>(d / LOS_STEP);
		for (int s = 1; s < steps; s++) {
			const float t = static_cast<float>(s) / static_cast<float>(steps);
			if (region_->heightAt(ax + (bx - ax) * t, az + (bz - az) * t) > ay + (by - ay) * t)
				return false;
		}
		return true;
	}
	if (indoor_ == nullptr)
		return false;
	const int steps = static_cast<int>(d / INDOOR_LOS_STEP);
	for (int s = 1; s < steps; s++) {
		const float t = static_cast<float>(s) / static_cast<float>(steps);
		if (indoor_->sectorHolding(ax + (bx - ax) * t, ay + (by - ay) * t, az + (bz - az) * t) < 0)
			return false;
	}
	return true;
}

bool MonsterGround::clear(float ax, float ay, float az, float bx, float by, float bz) const {
	return openLine(ax, ay, az, bx, by, bz) && (marks_ == nullptr || !marks_->between(ax, ay, az, bx, by, bz));
}

bool MonsterGround::openAt(float x, float y, float z) const {
	if (region_ != nullptr)
		return y >= region_->heightAt(x, z);
	return indoor_ != nullptr && indoor_->sectorHolding(x, y, z) >= 0;
}

std::optional<float> MonsterGround::waterLevel() const {
	if (region_ != nullptr)
		return region_->text.water;
	return indoor_ != nullptr ? indoor_->water : std::nullopt;
}

bool MonsterGround::underWater(float y) const {
	const std::optional<float> water = waterLevel();
	return water && y < *water;
}

float MonsterGround::waterOver(float ground) const {
	const std::optional<float> water = waterLevel();
	return water ? std::max(0.f, *water - ground) : 0.f;
}

void MonsterGround::keepIn(float& x, float& z) const {
	if (region_ == nullptr)
		return;
	x = std::clamp(x, EDGE, region_->sizeX() - EDGE);
	z = std::clamp(z, EDGE, region_->sizeZ() - EDGE);
}

// --- Monsters ---

void Monsters::findWays(const MonsterGround& world, const std::vector<Obstacle>& decor) {
	if (world.region() != nullptr)
		grid = WalkGrid(*world.region(), decor);
	else if (world.indoor() != nullptr)
		grid = WalkGrid(*world.indoor(), decor);
	for (Monster& m : all)
		m.forgetWay();
}

Monsters::Monsters(
	const MonsterGround& world,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	std::uint64_t seed
) {
	findWays(world, decor);
	Rng rng(seed);
	std::map<std::string, int> ordinals;
	for (const PlacedMonster& p : world.placed()) {
		const std::string line = lineKey(ordinals, p.id, p.key);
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
			m.key = groupKey(line, i);
			m.x = m.homeX = p.x + r * std::cos(a);
			m.z = m.homeZ = p.z + r * std::sin(a);
			std::optional<float> floor = world.floorUnder(m.x, p.y, m.z);
			if (!floor) { // indoors spread into the rock: at the group's middle
				m.x = m.homeX = p.x;
				m.z = m.homeZ = p.z;
				floor = world.floorAt(m.x, p.y, m.z);
			}
			// Outdoors none is spread into a wall or behind it (plan creatures-fences): nearer to the group's middle.
			for (float in = r / 2.f; in > 0.1f && world.openSky() && !grid.clearLine(p.x, p.z, m.x, m.z); in /= 2.f) {
				m.x = m.homeX = p.x + in * std::cos(a);
				m.z = m.homeZ = p.z + in * std::sin(a);
				floor = world.floorAt(m.x, p.y, m.z);
			}
			m.y = *floor;
			m.yawDeg = static_cast<float>((p.line * 97 + i * 61) % 360);
			m.health = row->hp;
			m.hostile = row->temper == Temper::Hostile;
			m.wander = p.wander.value_or(row->wander);
			m.standYaw = p.yaw;
			m.yawDeg = p.yaw.value_or(m.yawDeg);
			m.aloft = row->flies && row->temper != Temper::Timid;
			m.flyHeight = m.aloft ? cruiseHeight(world, *row, m.y) : 0.f;
			if (row->rise > 0.f) {
				m.state = MonsterState::Lie;
				m.risen = 0.f;
			}
			m.y = std::min(m.y + m.flyHeight, world.ceilingAt(m.x, m.y, m.z) - row->size);
			m.y = std::max(m.y, *floor);
			m.timer = static_cast<float>(rng.range(0, 30)) / 10.f;
			all.push_back(m);
		}
	}
}

float Monsters::distanceTo(const Spot& from, int i) const {
	const Monster& m = all[static_cast<size_t>(i)];
	return std::max(0.f, planDistance(m.x, m.z, from.x, from.z) - m.radius - from.radius);
}

float Monsters::sight(const Monster& m) const { return m.row->sight * strengthAt(*m.row, hour).senses; }

float Monsters::riseRange(const Monster& m) const { return m.row->rise * strengthAt(*m.row, hour).senses; }

bool Monsters::sees(const MonsterGround& world, int i, float x, float eye, float z) const {
	const Monster& m = all[static_cast<size_t>(i)];
	if (planDistance(m.x, m.z, x, z) > sight(m))
		return false;
	return world.clear(m.x, m.y + m.row->size * 0.5f, m.z, x, eye, z);
}

int Monsters::nearestInView(
	const MonsterGround& world,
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
		if (!m.alive() || m.state == MonsterState::Lie || d - m.radius > range || d - m.radius >= bestD)
			continue;
		// Close by, any direction in front counts: its edge may be in view while its middle is not.
		const bool ahead = d < m.radius + BodyTuning::RADIUS + 0.5f || (dx * aheadX + dz * aheadZ) >= cosHalf * d;
		if (ahead && world.clear(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z)) {
			best = static_cast<int>(i);
			bestD = d - m.radius;
		}
	}
	return best;
}

void Monsters::callPack(const Monster& caller) {
	for (Monster& o : all) {
		const bool calm = o.state == MonsterState::Idle || o.state == MonsterState::Wander ||
						  o.state == MonsterState::Home;
		if (!o.alive() || (!calm && !hunting(o)) || o.row->family != caller.row->family)
			continue;
		if (length(o.x - caller.x, o.z - caller.z) > PACK_CALL)
			continue;
		o.forgetWay();
		turnOn(o);
	}
}

void Monsters::callHerd(const Monster& caller, int foe) {
	if (!caller.row->pack || caller.row->temper != Temper::Timid)
		return;
	for (Monster& o : all) {
		const bool calm = o.state == MonsterState::Idle || o.state == MonsterState::Wander ||
						  o.state == MonsterState::Home;
		if (!calm || !o.row->pack || o.row->temper != Temper::Timid || o.fightsFor > 0.f ||
			length(o.x - caller.x, o.z - caller.z) > HERD_CALL)
			continue;
		o.foe = foe;
		o.lost = 0.f;
		o.state = MonsterState::Flee;
		o.forgetWay();
	}
}

void Monsters::turnOn(Monster& m) {
	m.lost = 0.f;
	if (m.state == MonsterState::Dead || m.fightsFor > 0.f)
		return;
	const bool shooting = m.state == MonsterState::Shoot && m.foe == THE_PARTY;
	m.foe = THE_PARTY;
	if (m.state == MonsterState::Lie || m.state == MonsterState::Rise) { // it stands up first (plan bog-dead)
		m.hostile = true;
		m.state = MonsterState::Rise;
		return;
	}
	if (m.row->temper == Temper::Timid) { // it runs (plan village-animals); the one struck may fight: fightBack
		m.state = MonsterState::Flee;
		m.forgetWay();
		return;
	}
	m.hostile = true;
	if (flinches(m))
		m.state = MonsterState::Flee;
	else if (!shooting) // a hit does not spoil a shot under way (plan village-guards)
		m.state = MonsterState::Chase;
}

void Monsters::fightBack(Monster& m) {
	const bool scared = m.scared || m.state == MonsterState::Flee;
	if (m.row->temper != Temper::Timid || !m.alive() || scared || flinches(m)) {
		turnOn(m);
		return;
	}
	m.lost = 0.f;
	if (m.fightsFor <= 0.f && !onParty(m)) {
		m.state = MonsterState::Chase;
		m.foe = THE_PARTY;
		m.forgetWay();
	}
}

void Monsters::turnAt(Monster& m, int foe, bool struck) {
	if (!m.alive())
		return;
	m.lost = 0.f;
	if (m.state == MonsterState::Lie || m.state == MonsterState::Rise) { // it stands up first
		m.state = MonsterState::Rise;
		m.foe = foe;
		return;
	}
	const bool scared = !struck || m.scared || m.state == MonsterState::Flee;
	const bool runs = flinches(m) || (m.row->temper == Temper::Timid && scared);
	if (!runs && after(m) && m.foe == foe)
		return;
	m.foe = foe;
	m.state = runs ? MonsterState::Flee : MonsterState::Chase;
	m.forgetWay();
}

bool Monsters::isEnemy(const Monster& a, const Monster& b) {
	if (&a == &b || !b.alive() || b.state == MonsterState::Lie || b.state == MonsterState::Rise)
		return false;
	if (a.fightsFor > 0.f && b.fightsFor <= 0.f && threatens(b))
		return true;
	return std::ranges::contains(a.row->enemies, b.row->family);
}

int Monsters::nearestFoe(const MonsterGround& world, int i, float& away) const {
	int best = THE_PARTY;
	away = sight(all[static_cast<size_t>(i)]);
	for (size_t k = 0; k < all.size(); k++) {
		const Monster& o = all[k];
		if (!isEnemy(all[static_cast<size_t>(i)], o))
			continue;
		const Spot at = spotOf(o);
		if (const float d = distanceTo(at, i); d < away && sees(world, i, at.x, at.eye, at.z)) {
			best = static_cast<int>(k);
			away = d;
		}
	}
	return best;
}

Spot Monsters::targetOf(int i, const PartySpot& party) const {
	const int foe = all[static_cast<size_t>(i)].foe;
	return foe == THE_PARTY ? party : spotOf(all[static_cast<size_t>(foe)]);
}

void Monsters::dropFoe(Monster& m) const {
	m.foe = THE_PARTY;
	if (after(m) || m.state == MonsterState::Flee) {
		m.state = MonsterState::Home;
		m.forgetWay();
	}
}

bool onParty(const Monster& m) { return after(m) && m.foe == THE_PARTY; }

bool threatens(const Monster& m) { return m.alive() && m.fightsFor <= 0.f && (m.hostile || onParty(m)); }

bool hasCondition(const Monster& m, MonsterCondition c) { return m.timers[static_cast<size_t>(c)] > 0.f; }

bool canAct(const Monster& m) { return !flees(m) && !helpless(m) && !calmed(m); }

bool helpless(const Monster& m) {
	return hasCondition(m, MonsterCondition::Stunned) || hasCondition(m, MonsterCondition::Held);
}

float speedFactor(const Monster& m) {
	if (helpless(m))
		return 0.f;
	return hasCondition(m, MonsterCondition::Slowed) ? 1.f / std::max(m.slow, 1.f) : 1.f;
}

float recoveryFactor(const Monster& m) { return hasCondition(m, MonsterCondition::Slowed) ? SLOWED_RECOVERY : 1.f; }

bool flees(const Monster& m) {
	return hasCondition(m, MonsterCondition::Turned) || hasCondition(m, MonsterCondition::Frightened);
}

bool hunting(const Monster& m) { return m.hunt.left > 0.f; }

bool calmed(const Monster& m) { return hasCondition(m, MonsterCondition::Calmed); }

bool Monster::suffer(MonsterCondition c, float seconds, float divisor) {
	const auto k = static_cast<size_t>(c);
	Hardened& h = hardened[k];
	if (c != MonsterCondition::Slowed)
		seconds = std::ldexp(seconds, -h.times);
	if (seconds < CONDITION_LEAST)
		return false;
	if (c == MonsterCondition::Slowed)
		slow = hasCondition(*this, c) ? std::max(slow, divisor) : divisor;
	else if (c == MonsterCondition::Calmed) {
		setCondition(MonsterCondition::Turned, 0.f);
		setCondition(MonsterCondition::Frightened, 0.f);
	} else if (c == MonsterCondition::Frightened)
		setCondition(MonsterCondition::Calmed, 0.f);
	timers[k] = std::max(timers[k], seconds);
	h.times++;
	h.left = timers[k] + HARDENED_SECONDS;
	return true;
}

bool Monster::startWasting(int amount) {
	const float left = timers[static_cast<size_t>(MonsterCondition::Wasting)];
	const bool fresh = left <= 0.f;
	waste = fresh ? amount : std::max(waste, amount);
	// The ticks fall on the multiples of WASTE_TICK left: renewed, it keeps its place between two of them.
	const float toTick = fresh ? WASTE_TICK : left - WASTE_TICK * (std::ceil(left / WASTE_TICK) - 1.f);
	setCondition(MonsterCondition::Wasting, WASTE_SECONDS - WASTE_TICK + toTick);
	return fresh;
}

namespace {
// The ticks of a drain with `left` seconds to go that fall within the next `seconds`.
int wasteTicks(float left, float seconds) {
	const auto due = [](float s) { return static_cast<int>(std::ceil(std::max(s, 0.f) / WASTE_TICK)); };
	return due(left) - due(left - seconds);
}
} // namespace

bool Monsters::hit(const MonsterGround& world, int i, int damage, int by) {
	Monster& m = all[static_cast<size_t>(i)];
	if (!m.alive())
		return false;
	const bool byParty = by == THE_PARTY;
	if (byParty && !m.struck) { // plan reputation: who began
		m.struck = true;
		m.prey = !onParty(m);
	}
	m.health -= std::max(damage, 0);
	if (damage > 0) {
		m.hurt = HURT_SECONDS;
		// A hit ends Turn Undead on it (plan magic-normal-spells), a fright and a calm (plan monster-conditions).
		for (const MonsterCondition c :
			 {MonsterCondition::Turned, MonsterCondition::Frightened, MonsterCondition::Calmed})
			m.setCondition(c, 0.f);
	}
	if (m.health <= 0) {
		kill(i);
	} else if (byParty)
		fightBack(m);
	else {
		Monster& hunter = all[static_cast<size_t>(by)];
		if (hunting(hunter) && damage > 0) { // its bite holds the prey back (plan wolves-hunt-deer)
			m.suffer(MonsterCondition::Slowed, LAMED_SECONDS, LAMED);
			hunter.hunt.left = std::max(hunter.hunt.left, HUNT_HOLD);
		}
		turnAt(m, by, !hunting(hunter)); // prey runs, unwounded too
	}
	// Those near that see it join: its kind turns hostile (a peaceful one's too), the hostile ones come; an animal's
	// kind runs, but for those already fighting for themselves (plan animals-fight-back).
	for (size_t j = 0; j < all.size(); j++) {
		Monster& o = all[j];
		if (static_cast<int>(j) == i || static_cast<int>(j) == by || !o.alive() || o.fightsFor > 0.f ||
			!sees(world, static_cast<int>(j), m.x, m.y + 0.5f, m.z))
			continue;
		const bool fights = after(o) || o.state == MonsterState::Flee;
		if (!byParty) { // its calm kin go for the one that struck, the others have their own fight
			if (o.row->family == m.row->family && !fights)
				turnAt(o, by, false);
			continue;
		}
		if (o.row->temper == Temper::Timid && after(o))
			continue;
		if (o.row->family == m.row->family || o.hostile) {
			if (!o.struck && !onParty(o)) { // it comes because the party struck the other one
				o.struck = true;
				o.prey = m.prey;
			}
			if (after(o) && o.foe != THE_PARTY && !hunting(o)) { // it ends its own fight first
				o.hostile = true;
				continue;
			}
			turnOn(o);
		}
	}
	callHerd(m, by);
	return !m.alive();
}

int Monsters::join(Monster m) {
	turnOn(m);
	all.push_back(std::move(m));
	return static_cast<int>(all.size()) - 1;
}

int Monsters::add(const MonsterGround& world, const MonsterRow& row, std::string key, float x, float z) {
	Monster m;
	m.row = &row;
	m.key = std::move(key);
	m.bounty = true;
	m.x = m.homeX = x;
	m.z = m.homeZ = z;
	const float ground = world.floorAt(x, 0.f, z);
	m.health = row.hp;
	m.hostile = row.temper == Temper::Hostile;
	m.wander = row.wander;
	m.aloft = row.flies && row.temper != Temper::Timid;
	m.flyHeight = m.aloft ? cruiseHeight(world, row, ground) : 0.f;
	m.y = ground + m.flyHeight;
	m.timer = WANDER_PAUSE;
	all.push_back(std::move(m));
	return static_cast<int>(all.size()) - 1;
}

bool Monsters::mayShoot(const MonsterGround& world, int i, const Spot& target) const {
	const Monster& m = all[static_cast<size_t>(i)];
	const bool after = m.state == MonsterState::Chase || m.state == MonsterState::Shoot;
	const float d = distanceTo(target, i);
	return m.row->shotRange > 0.f && after && canAct(m) && d > m.row->reach && d <= m.row->shotRange &&
		   sees(world, i, target.x, target.eye, target.z);
}

void Monsters::kill(int i) {
	Monster& m = all[static_cast<size_t>(i)];
	m.health = std::min(m.health, 0);
	m.state = MonsterState::Dead;
	m.timer = DIE_SECONDS;
	m.forgetWay();
}

void Monsters::walk(
	const MonsterGround& world,
	const Ground& ground,
	Monster& m,
	float toX,
	float toZ,
	float speed,
	float seconds
) const {
	speed *= speedFactor(m);
	const float dx = toX - m.x, dz = toZ - m.z, d = length(dx, dz);
	if (d < 0.01f || speed <= 0.f)
		return;
	m.yawDeg = yawToward(m.x, m.z, toX, toZ);
	if (m.aloft && world.openSky()) {
		const float step = std::min(d, speed * seconds);
		m.x += dx / d * step;
		m.z += dz / d * step;
		return;
	}
	// Indoors a flyer moves as a walker on the floor under it (the walls stop it), its height its own.
	Body body;
	body.x = m.x;
	body.z = m.z;
	body.feet = m.aloft ? world.floorAt(m.x, m.y, m.z) : m.y;
	MoveInput in;
	in.forward = std::min(1.f, d / std::max(speed * seconds, 0.001f));
	in.yawDeg = m.yawDeg;
	in.speed = speed;
	moveBody(ground, body, in, seconds);
	m.x = body.x;
	m.z = body.z;
	if (!m.aloft)
		m.y = body.feet;
}

void Monsters::shove(const Ground& ground, Monster& m, float dx, float dz, bool byParty) const {
	const float d = length(dx, dz);
	if (d < 1e-4f)
		return;
	Body body;
	body.x = m.x;
	body.z = m.z;
	body.feet = m.y;
	MoveInput in;
	in.forward = 1.f;
	in.yawDeg = yawToward(0.f, 0.f, dx, dz);
	in.speed = d / SHOVE_SECONDS;
	moveBody(ground, body, in, SHOVE_SECONDS);
	// One already off the walked ground (the bog's dead in deep water) is only kept apart from its kind.
	if (!grid.onGround(body.x, body.z) && (byParty || grid.onGround(m.x, m.z)))
		return;
	m.x = body.x;
	m.z = body.z;
	m.y = body.feet;
}

void Monsters::walkRound(
	const MonsterGround& world,
	const Ground& ground,
	Monster& m,
	PlanPoint to,
	bool anew,
	float speed,
	float seconds
) {
	if (m.pathAge <= 0.f && (m.path.empty() || anew)) {
		if (searches == 0) { // on along the old way until its turn comes
			if (m.path.empty())
				return;
		} else {
			searches--;
			m.path = grid.path(m.x, m.z, to.x, to.z);
			m.pathAge = WalkGrid::reaches(m.path, to) ? PATH_AGE : NO_WAY_AGE;
			m.toNext = std::numeric_limits<float>::max();
		}
	}
	if (!m.path.empty()) {
		const float left = planDistance(m.x, m.z, m.path.back().x, m.path.back().z);
		if (left < m.toNext - WAY_GAIN) {
			m.toNext = left;
			m.held = 0.f;
		} else
			m.held += seconds;
		if (left < WAY_REACHED || m.held > HELD_LIMIT) {
			m.path.pop_back();
			m.toNext = std::numeric_limits<float>::max();
		}
	}
	m.halted = m.path.empty();
	if (!m.halted)
		walk(world, ground, m, m.path.back().x, m.path.back().z, speed, seconds);
}

void Monsters::flee(
	const MonsterGround& world,
	const Ground& ground,
	Monster& m,
	const Spot& from,
	float seconds
) const {
	const float dx = m.x - from.x, dz = m.z - from.z, d = std::max(length(dx, dz), 0.01f);
	const PlanPoint away{m.x + dx / d * FLEE_STEP, m.z + dz / d * FLEE_STEP};
	if ((m.aloft && world.openSky()) || grid.straight(m.x, m.z, away.x, away.z)) {
		m.pathAge = 0.f;
		walk(world, ground, m, away.x, away.z, m.row->speed, seconds);
		return;
	}
	m.pathAge -= seconds;
	if (m.pathAge <= 0.f || planDistance(m.x, m.z, m.goalX, m.goalZ) < WAY_REACHED) {
		const PlanPoint out = wayOut(m, from).value_or(PlanPoint{m.x, m.z});
		m.goalX = out.x;
		m.goalZ = out.z;
		m.pathAge = FLEE_KEEP;
	}
	m.halted = planDistance(m.x, m.z, m.goalX, m.goalZ) < WAY_REACHED;
	if (!m.halted)
		walk(world, ground, m, m.goalX, m.goalZ, m.row->speed, seconds);
}

std::optional<PlanPoint> Monsters::wayOut(const Monster& m, const Spot& from) const {
	const float now = planDistance(m.x, m.z, from.x, from.z);
	std::optional<PlanPoint> best;
	float farthest = now + FLEE_GAIN;
	for (int k = 0; k < FLEE_WAYS; k++) {
		const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(k) / FLEE_WAYS;
		for (const float metres : {FLEE_STEP, FLEE_STEP / 2.f, FLEE_STEP / 4.f}) {
			const PlanPoint to{m.x + std::cos(a) * metres, m.z + std::sin(a) * metres};
			// Not towards the one it flees: it would run past it, under its blows.
			const bool towards = std::cos(a) * (from.x - m.x) + std::sin(a) * (from.z - m.z) > now * 0.5f;
			const float there = planDistance(to.x, to.z, from.x, from.z);
			if (towards || there <= farthest || !grid.straight(m.x, m.z, to.x, to.z))
				continue;
			best = to;
			farthest = there;
			break;
		}
	}
	return best;
}

namespace {

// One with a `yaw` in its place, not on its way (plan town-horses): it is not pushed about.
bool standsFast(const Monster& m) { return m.standYaw && m.state == MonsterState::Idle; }

// The last steps back to its exact place, and the turn to look its way.
void settle(Monster& m, float standYaw, float seconds) {
	const float dx = m.homeX - m.x, dz = m.homeZ - m.z;
	const float share = std::min(1.f, SETTLE_SPEED * seconds / std::max(length(dx, dz), 0.001f));
	m.x += dx * share;
	m.z += dz * share;
	const float turn = SETTLE_TURN * seconds;
	m.yawDeg += std::clamp(std::remainder(standYaw - m.yawDeg, 360.f), -turn, turn);
}

// Its next state, on a way found anew.
void enter(Monster& m, MonsterState state) {
	m.state = state;
	m.forgetWay();
}

// Its hardening against each condition wears off.
void soften(Monster& m, float seconds) {
	for (Monster::Hardened& h : m.hardened) {
		h.left = std::max(0.f, h.left - seconds);
		if (h.left <= 0.f)
			h.times = 0;
	}
}

} // namespace

// One monster in one update (plan monster-update-split): what its steps share. Monsters::update calls the steps in
// order; a new behaviour goes into the step it belongs to. The order of the events and of the random draws is part of
// the behaviour: the scenarios replay the same fights.
struct Monsters::Step {
	Monsters& them;
	const MonsterGround& world;
	const Ground& ground;
	const PartySpot& party;
	const float seconds;
	Rng& rng;
	std::vector<MonsterEvent>& events;
	const int i; // its index
	Monster& m;
	const MonsterRow& row;

	Spot target; // the one it is after
	float ground0 = 0.f; // the floor under it before it moves
	const bool bird; // a timid flyer: on the wing only while it flees or fights
	bool free = false; // it flies straight, over everything
	float aimHeight = 0.f; // a flyer: metres over the ground it makes for

	Step(
		Monsters& monsters,
		const MonsterGround& onWorld,
		const Ground& onGround,
		const PartySpot& partySpot,
		float dt,
		Rng& dice,
		std::vector<MonsterEvent>& out,
		int index
	)
		: them(monsters), world(onWorld), ground(onGround), party(partySpot), seconds(dt), rng(dice), events(out),
		  i(index), m(monsters.all[static_cast<size_t>(index)]), row(*m.row),
		  bird(row.flies && row.temper == Temper::Timid) {}

	void run();

  private:
	// What it makes of the party just now (think).
	struct Look {
		float toParty = 0.f; // metres
		bool seen = false;
		bool calm = false; // about its own business: idle, wandering, on its way home
		bool notices = false; // it goes for the party
	};

	void waste();
	void lieDead();
	void chooseFoe();

	// Which state comes next.
	void think();
	void thinkLying(const Look& look);
	void thinkRising();
	void obeyConditions(bool seen);
	[[nodiscard]] Look lookAround(bool seen, float toParty) const;
	bool seekFoe(const Look& look);
	bool seekPrey(const Look& look);
	void meetParty(const Look& look);
	void thinkFighting();
	void thinkFleeing();
	void thinkIdle();
	void thinkHome();

	// What it does in its state.
	void takeWing();
	void act();
	void chase();
	bool keepAway();
	void attack();
	void shoot();
	void wander();
	void goHome();
	void rise();
	void keepHeight();
	void face() { m.yawDeg = yawToward(m.x, m.z, target.x, target.z); }
};

// --- Which state comes next ---

void Monsters::Step::think() {
	const float toParty = them.distanceTo(party, i);
	const bool seen = !party.unseen && them.sees(world, i, party.x, party.eye, party.z);
	if (m.state == MonsterState::Flee)
		m.scared = true;
	else if (m.state == MonsterState::Idle || m.state == MonsterState::Wander)
		m.scared = false;
	if (m.state == MonsterState::Lie)
		return thinkLying({.toParty = toParty, .seen = seen});
	if (m.state == MonsterState::Rise)
		return thinkRising();
	obeyConditions(seen);
	const Look look = lookAround(seen, toParty);
	if (seekFoe(look) || seekPrey(look))
		return; // its way there from the next step on
	meetParty(look);
	switch (m.state) {
	case MonsterState::Chase:
	case MonsterState::Shoot:
	case MonsterState::Attack:
		thinkFighting();
		break;
	case MonsterState::Flee:
		thinkFleeing();
		break;
	case MonsterState::Idle:
		thinkIdle();
		break;
	case MonsterState::Wander:
		if (planDistance(m.x, m.z, m.goalX, m.goalZ) < 0.3f)
			m.state = MonsterState::Idle;
		break;
	case MonsterState::Home:
		thinkHome();
		break;
	case MonsterState::Lie:
	case MonsterState::Rise:
	case MonsterState::Dead:
		break;
	}
}

// Hidden until the party comes near (plan bog-dead).
void Monsters::Step::thinkLying(const Look& look) {
	if (m.hostile && m.fightsFor <= 0.f && look.seen && look.toParty <= them.riseRange(m) && !flees(m)) {
		m.state = MonsterState::Rise;
		events.push_back({MonsterEvent::Kind::Noticed, i});
	}
}

void Monsters::Step::thinkRising() {
	if (m.risen < 1.f)
		return;
	enter(m, flees(m) ? MonsterState::Flee : MonsterState::Chase);
	m.lost = 0.f;
}

// Plan monster-conditions: what a fright, a turning or a calm makes it do, and the way back from them.
void Monsters::Step::obeyConditions(bool seen) {
	if (flees(m)) { // turned, frightened: it flees while the party is in sight, never bites
		if (after(m) || (seen && m.state != MonsterState::Flee))
			enter(m, MonsterState::Flee);
		m.foe = THE_PARTY; // the party's spells are what it fears
		m.strayed = true;
	} else if (calmed(m) || (party.unseen && onParty(m))) { // home, the party forgotten (plan magic-master too)
		if (after(m) || m.state == MonsterState::Flee)
			enter(m, MonsterState::Home);
	} else if (m.strayed) { // no longer afraid: back to its place, or at the party again where it sees it (meetParty)
		if (!after(m))
			enter(m, MonsterState::Home);
		m.strayed = false;
	}
}

Monsters::Step::Look Monsters::Step::lookAround(bool seen, float toParty) const {
	const bool territorial = row.temper == Temper::Territorial && toParty <= row.reach * 2.f && !party.unseen;
	return {
		.toParty = toParty,
		.seen = seen,
		.calm = !flees(m) && !calmed(m) &&
				(m.state == MonsterState::Idle || m.state == MonsterState::Wander || m.state == MonsterState::Home),
		// One that fights for the party leaves it alone (plan monsters-fight-monsters).
		.notices = m.fightsFor <= 0.f && row.temper != Temper::Timid && ((m.hostile && seen) || territorial),
	};
}

// An enemy among the monsters, taken before the party when nearer (plan monsters-fight-monsters). True: it goes for it.
bool Monsters::Step::seekFoe(const Look& look) {
	if (!look.calm || !hunts(m) || flinches(m) || look.toParty > FOE_NEAR)
		return false;
	m.foeLook -= seconds;
	if (m.foeLook > 0.f)
		return false;
	m.foeLook = FOE_LOOK;
	float away = 0.f;
	const int foe = them.nearestFoe(world, i, away);
	if (foe == THE_PARTY || (look.notices && look.toParty <= away + FOE_PARTY))
		return false;
	turnAt(m, foe, true);
	return true;
}

// Prey in the party's sight (plan wolves-hunt-deer). True: the hunt is on.
bool Monsters::Step::seekPrey(const Look& look) {
	if (!look.calm || look.notices || row.hunts.empty() || flinches(m) || m.hunt.rest > 0.f || look.toParty > HUNT_SEEN)
		return false;
	m.foeLook -= seconds;
	if (m.foeLook > 0.f)
		return false;
	m.foeLook = FOE_LOOK;
	return them.startHunt(world, i, party, rng);
}

// A calm one and the party: an animal runs from it, another goes for it.
void Monsters::Step::meetParty(const Look& look) {
	if (!look.calm)
		return;
	if (row.temper == Temper::Timid) {
		if (row.shy > 0.f && look.seen && look.toParty <= row.shy) {
			enter(m, MonsterState::Flee);
			them.callHerd(m, THE_PARTY);
		}
	} else if (look.notices) {
		m.foe = THE_PARTY;
		enter(m, flinches(m) ? MonsterState::Flee : MonsterState::Chase);
		m.lost = 0.f;
		events.push_back({MonsterEvent::Kind::Noticed, i});
	}
}

// Chasing, attacking or shooting: which of them, or no longer.
void Monsters::Step::thinkFighting() {
	const bool inSight = !target.unseen && them.sees(world, i, target.x, target.eye, target.z);
	m.lost = inSight ? 0.f : m.lost + seconds;
	const bool holds = !m.hostile && row.temper != Temper::Timid && (m.foe == THE_PARTY || !hunts(m));
	const bool strayed = holds &&
						 planDistance(m.homeX, m.homeZ, target.x, target.z) > m.wander + TERRITORY + row.reach * 2.f;
	if (flinches(m))
		enter(m, MonsterState::Flee);
	else if (m.lost > GIVE_UP || strayed)
		enter(m, MonsterState::Home);
	else if (them.distanceTo(target, i) <= row.reach)
		m.state = MonsterState::Attack;
	else if (m.state != MonsterState::Shoot || m.timer <= 0.f) { // else the shot under way
		// Between two shots it comes nearer (plan village-guards): the bow first, then the axe.
		m.state = MonsterState::Chase;
		if (m.ready <= 0.f && them.mayShoot(world, i, target)) {
			enter(m, MonsterState::Shoot);
			m.timer = SHOT_SECONDS;
			m.ready = SHOT_SECONDS + m.recovery * recoveryFactor(m);
		}
	}
}

// Whether it has run far enough, and where it goes then.
void Monsters::Step::thinkFleeing() {
	const float away = planDistance(m.x, m.z, target.x, target.z);
	const float farOff = std::max(them.sight(m), row.shy * 2.f); // an animal's
	if (row.temper == Temper::Timid && !row.flies) {
		// From a hunter that gave up it need not run as far (plan wolves-hunt-deer).
		const bool chased = m.foe == THE_PARTY || after(them.all[static_cast<size_t>(m.foe)]);
		if (away > (chased ? farOff : row.shy))
			enter(m, MonsterState::Home); // a farm animal goes back to its yard
	} else if (row.temper == Temper::Timid) { // a bird lands where it lost the party, on open ground
		if (away > farOff && them.grid.walkable(m.x, m.z)) {
			m.state = MonsterState::Idle;
			m.homeX = m.x;
			m.homeZ = m.z;
			m.timer = WANDER_PAUSE;
		}
	} else if (away <= them.sight(m)) {
		return;
	} else if (row.rise > 0.f || m.bounty) {
		enter(m, MonsterState::Home); // back to its bed (plan bog-dead), a bounty to its place
	} else if (flees(m)) { // it waits out its fear past the party's sight; its place stays its place
		m.state = MonsterState::Idle;
		m.timer = WANDER_PAUSE;
	} else {
		m.state = MonsterState::Wander;
		m.homeX = m.x; // it wanders where it lost the party
		m.homeZ = m.z;
		m.timer = WANDER_PAUSE;
	}
}

// Its pause over, it picks a place near its own to wander to.
void Monsters::Step::thinkIdle() {
	m.timer -= seconds;
	if (m.timer > 0.f || m.wander <= 0.f || row.speed <= 0.f)
		return;
	for (int tries = 0; tries < 8; tries++) {
		const float a = static_cast<float>(rng.range(0, 359)) * std::numbers::pi_v<float> / 180.f;
		const float r = m.wander * static_cast<float>(rng.range(20, 100)) / 100.f;
		const float gx = m.homeX + r * std::cos(a), gz = m.homeZ + r * std::sin(a);
		if ((m.aloft && world.openSky()) || (them.grid.walkable(gx, gz) && them.grid.straight(m.x, m.z, gx, gz))) {
			m.goalX = gx;
			m.goalZ = gz;
			m.state = MonsterState::Wander;
			break;
		}
	}
	m.timer = WANDER_PAUSE * (1.f + static_cast<float>(rng.range(0, 100)) / 100.f);
}

void Monsters::Step::thinkHome() {
	// Not with a fence between (plan creatures-fences), unless it can come no nearer.
	if (planDistance(m.x, m.z, m.homeX, m.homeZ) < HOME_SLACK &&
		((m.aloft && world.openSky()) || m.halted || them.grid.clearLine(m.x, m.z, m.homeX, m.homeZ)))
		enter(m, row.rise > 0.f && !m.bounty ? MonsterState::Lie : MonsterState::Idle);
}

// --- What it does in its state ---

void Monsters::Step::act() {
	switch (m.state) {
	case MonsterState::Chase:
		chase();
		break;
	case MonsterState::Attack:
		attack();
		break;
	case MonsterState::Shoot:
		shoot();
		break;
	case MonsterState::Flee:
		them.flee(world, ground, m, target, seconds);
		break;
	case MonsterState::Wander:
		wander();
		break;
	case MonsterState::Home:
		goHome();
		break;
	case MonsterState::Rise:
		rise();
		break;
	case MonsterState::Idle:
		if (m.standYaw)
			settle(m, *m.standYaw, seconds);
		break;
	case MonsterState::Lie:
	case MonsterState::Dead:
		break;
	}
}

// An archer with a clear shot (plan bandits-thieves): it waits where it is for its next one, or backs off from a party
// that came too near; cornered it looks at it. False: it has to come nearer.
bool Monsters::Step::keepAway() {
	const float d = them.distanceTo(target, i);
	if (row.keep <= 0.f || d > row.shotRange || !them.sees(world, i, target.x, target.eye, target.z))
		return m.backing = false;
	m.backing = d < row.keep * (m.backing ? std::min(KEEP_SLACK, row.shotRange / row.keep) : 1.f);
	if (m.backing)
		them.flee(world, ground, m, target, seconds);
	else
		m.halted = true;
	if (m.halted)
		face();
	return true;
}

void Monsters::Step::chase() {
	if (keepAway())
		return;
	m.pathAge -= seconds;
	if (free || them.grid.straight(m.x, m.z, target.x, target.z)) {
		// It stops short of the one it is after, inside its reach: before the party's view, not under it.
		const float dx = m.x - target.x, dz = m.z - target.z, d = std::max(length(dx, dz), 0.01f);
		const float stop = m.radius + target.radius + row.reach * STANDOFF;
		m.forgetWay();
		if (d > stop)
			them.walk(world, ground, m, target.x + dx / d * stop, target.z + dz / d * stop, row.speed, seconds);
		else
			face();
	} else {
		them.walkRound(world, ground, m, {target.x, target.z}, true, row.speed, seconds);
		if (m.halted)
			face();
	}
	if (m.aloft && row.hover <= 0.f && them.distanceTo(target, i) < row.reach * 3.f && m.ready <= 0.f)
		aimHeight = target.feet - ground0 + SWOOP_HEIGHT;
}

void Monsters::Step::attack() {
	face();
	const float swoop = target.feet + SWOOP_HEIGHT;
	if (m.aloft && row.hover <= 0.f && m.ready <= 0.f)
		aimHeight = swoop - ground0;
	const bool down = !m.aloft || row.hover > 0.f || std::abs(m.y - swoop) < 0.5f;
	if (m.ready <= 0.f && down) {
		events.push_back({MonsterEvent::Kind::Bite, i, m.foe});
		m.ready = m.recovery * recoveryFactor(m);
	}
}

void Monsters::Step::shoot() {
	face();
	const float before = m.timer;
	m.timer = std::max(0.f, m.timer - seconds);
	if (before > SHOT_AFTER && m.timer <= SHOT_AFTER)
		events.push_back({MonsterEvent::Kind::Shot, i, m.foe});
}

void Monsters::Step::wander() {
	const float x0 = m.x, z0 = m.z, pace = bird && !m.aloft ? row.speed * BIRD_WALK : wanderPace(row);
	them.walk(world, ground, m, m.goalX, m.goalZ, pace, seconds);
	if (seconds > 0.f && planDistance(x0, z0, m.x, m.z) < pace * seconds * STUCK_SPEED)
		m.state = MonsterState::Idle;
}

void Monsters::Step::goHome() {
	// An animal at the wander's pace, which its walk clip is timed for: its feet do not slide (plan town-horses).
	const float animalPace = bird && !m.aloft ? row.speed * BIRD_WALK : wanderPace(row);
	const float homePace = row.temper == Temper::Timid ? animalPace : row.speed * WANDER_PACE * 1.5f;
	m.pathAge -= seconds;
	if (free || (m.path.empty() && them.grid.straight(m.x, m.z, m.homeX, m.homeZ)))
		them.walk(world, ground, m, m.homeX, m.homeZ, homePace, seconds);
	else
		them.walkRound(world, ground, m, {m.homeX, m.homeZ}, false, homePace, seconds);
}

// It turns to the one it goes for as it stands up, there by the end.
void Monsters::Step::rise() {
	if (const float left = (1.f - m.risen) * RISE_SECONDS; left > 0.f)
		m.yawDeg += std::remainder(yawToward(m.x, m.z, target.x, target.z) - m.yawDeg, 360.f) *
					std::min(1.f, seconds / left);
}

// --- The steps round them ---

// A drain's ticks: it loses health, but nobody struck it: no one turns on the party for it.
void Monsters::Step::waste() {
	const int ticks = m.alive() ? wasteTicks(m.timers[static_cast<size_t>(MonsterCondition::Wasting)], seconds) : 0;
	if (ticks <= 0)
		return;
	m.health -= m.waste * ticks;
	m.hurt = HURT_SECONDS;
	if (m.health <= 0) {
		them.kill(i);
		events.push_back({MonsterEvent::Kind::Wasted, i});
	}
}

// A flyer drops; the bog's dead float on the water, to be seen and looted (plan bog-dead).
void Monsters::Step::lieDead() {
	m.timer = std::max(0.f, m.timer - seconds);
	const bool floats = row.rise > 0.f || row.hover > 0.f;
	const float bed = ground0 + (floats ? std::max(0.f, world.waterOver(ground0) - CORPSE_DRAFT) : 0.f);
	m.y = m.y < bed ? std::min(bed, m.y + FLOAT_SPEED * seconds) : std::max(bed, m.y - CLIMB_SPEED * 2.f * seconds);
}

// Whether its foe still stands, and its hunt.
void Monsters::Step::chooseFoe() {
	const bool engaged = after(m) || m.state == MonsterState::Flee || m.state == MonsterState::Rise;
	const bool spell = m.fightsFor > 0.f; // it leaves the party alone; once it is over it goes home first
	m.fightsFor = std::max(0.f, m.fightsFor - seconds);
	const bool foeDead = m.foe != THE_PARTY && !them.all[static_cast<size_t>(m.foe)].alive();
	if (foeDead || (spell && (m.fightsFor <= 0.f || onParty(m))))
		them.dropFoe(m);
	else if (!engaged)
		m.foe = THE_PARTY;
	if (hunting(m) && (m.foe == THE_PARTY || !after(m))) // caught, or turned on the party, or afraid
		m.hunt.left = 0.f;
	if (hunting(m))
		them.followHunt(world, i, party, seconds, events);
	else
		m.hunt.rest = std::max(0.f, m.hunt.rest - seconds);
}

// Whether it is on the wing, and the height it makes for.
void Monsters::Step::takeWing() {
	if (bird) // on the wing while it flees or fights, until it lands
		m.aloft = m.state == MonsterState::Flee || after(m) || m.y - ground0 > 0.05f;
	free = m.aloft && world.openSky();
	aimHeight = cruiseHeight(world, row, ground0);
	if (bird && !after(m))
		aimHeight = m.state == MonsterState::Flee ? TAKE_WING : 0.f;
}

void Monsters::Step::keepHeight() {
	if (!m.aloft)
		return;
	const float ground1 = world.floorAt(m.x, m.y, m.z);
	const float height = m.y - ground1;
	const float step = CLIMB_SPEED * seconds;
	m.y = ground1 + std::clamp(aimHeight, height - step, height + step);
	m.y = std::min(m.y, world.ceilingAt(m.x, ground1, m.z) - row.size); // indoors: under the ceiling
	m.y = std::max(m.y, ground1 + (bird ? 0.f : 0.3f)); // a bird lands
}

void Monsters::Step::run() {
	m.hurt = std::max(0.f, m.hurt - seconds);
	waste();
	for (float& t : m.timers)
		t = std::max(0.f, t - seconds);
	ground0 = world.floorAt(m.x, m.y, m.z);
	if (!m.alive())
		return lieDead();
	soften(m, seconds);
	m.ready = std::max(0.f, m.ready - seconds);
	if (helpless(m)) { // plan monster-conditions: it stands (a flyer hangs), a shot under way is spoilt
		if (m.state == MonsterState::Shoot)
			m.state = MonsterState::Chase;
		return;
	}
	const size_t before = events.size();
	chooseFoe();
	target = them.targetOf(i, party);
	think();
	target = them.targetOf(i, party); // it may have picked another
	if (events.size() > before && row.pack)
		them.callPack(m);
	m.halted = false;
	takeWing();
	if (m.state == MonsterState::Lie || m.state == MonsterState::Rise)
		m.risen = std::clamp(m.risen + (m.state == MonsterState::Rise ? 1.f : -1.f) * seconds / RISE_SECONDS, 0.f, 1.f);
	act();
	world.keepIn(m.x, m.z);
	keepHeight();
}

std::vector<MonsterEvent>
Monsters::update(const MonsterGround& world, const Ground& ground, const PartySpot& party, float seconds, Rng& rng) {
	seconds = std::clamp(seconds, 0.f, MAX_SECONDS);
	std::vector<MonsterEvent> events;
	searches = PATH_SEARCHES;
	for (size_t at = 0; at < all.size(); at++)
		Step(*this, world, ground, party, seconds, rng, events, static_cast<int>(at)).run();
	keepApart(ground, party);
	return events;
}

void Monsters::keepApart(const Ground& ground, const PartySpot& party) {
	for (size_t a = 0; a < all.size(); a++) {
		Monster& m = all[a];
		if (!m.alive() || m.aloft)
			continue;
		const float dx = m.x - party.x, dz = m.z - party.z, d = length(dx, dz);
		const float apart = m.radius + BodyTuning::RADIUS;
		const bool stands = standsFast(m);
		if (d < apart && d > 0.001f && !stands) { // one that stands blocks with its box alone
			shove(ground, m, dx / d * (apart - d), dz / d * (apart - d), true);
		}
		for (size_t b = a + 1; b < all.size(); b++) {
			Monster& o = all[b];
			if (!o.alive() || o.aloft)
				continue;
			const float ex = o.x - m.x, ez = o.z - m.z, e = length(ex, ez), want = (m.radius + o.radius) * 0.8f;
			if (e < want && e > 0.001f) {
				// One that stands stays, the other goes all the way; two that stand were placed so.
				const float mine = stands ? 0.f : (want - e) * (standsFast(o) ? 1.f : 0.5f);
				const float theirs = standsFast(o) ? 0.f : (want - e) * (stands ? 1.f : 0.5f);
				shove(ground, m, -ex / e * mine, -ez / e * mine, false);
				shove(ground, o, ex / e * theirs, ez / e * theirs, false);
			}
		}
	}
}
