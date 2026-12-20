#include "fight_state.h"
#include "character_stats.h"
#include "combat.h"
#include "magic.h"
#include "../world/game_time.h"
#include "../core/logger.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <numbers>
#include <utility>

namespace {

constexpr float ARROW_SPEED = 40.f; // metres a second
constexpr float MISS_SPREAD = 0.15f; // a missing shot flies this far off (a share of the way), sideways and up

} // namespace

std::vector<FightEvent> FightState::takeEvents() { return std::exchange(events_, {}); }

void FightState::say(std::string text) { events_.push_back({FightEvent::Kind::Message, -1, std::move(text)}); }

void FightState::sound(FightEvent::Kind kind, int monster) { events_.push_back({kind, monster, {}}); }

void FightState::enter(
	const MonsterGround& world,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	const std::string& map,
	const ShapeOf& shapeOf,
	std::vector<std::string>& errors
) {
	remember();
	world_ = world;
	map_ = map;
	missiles_.clear();
	decor_ = decor;
	monsters_ = Monsters{};
	shown_.clear();
	gone_.clear();
	if (world_.empty())
		return;
	for (const PlacedMonster& p : world_.placed())
		if (const MonsterRow* row = tables.monster(p.id); row != nullptr)
			if (const ModelInfo* info = shapeOf(*row, errors))
				shapes_[row->id] = info;
	place(tables, decor);
	for (size_t i = 0; i < monsters_.all.size(); i++)
		restore(i);
}

void FightState::restore(size_t i) {
	const auto it = memory_.find(map_);
	if (it == memory_.end())
		return;
	Monster& m = monsters_.all[i];
	const auto dead = it->second.dead.find(m.key);
	if (dead == it->second.dead.end() || shown_[i].info == nullptr)
		return;
	// The kills remembered: their corpses where they fell, the looted ones gone (MM6's way).
	monsters_.kill(static_cast<int>(i));
	m.timer = 0.f;
	m.x = dead->second.x;
	m.y = dead->second.y;
	m.z = dead->second.z;
	m.yawDeg = dead->second.yawDeg;
	gone_[i] = dead->second.looted;
	Shown& s = shown_[i];
	s.state = ModelState::Die;
	const ModelState die = s.info->Shown(ModelState::Die);
	s.playback[static_cast<size_t>(die)].frame = static_cast<float>(s.info->Clip(die).frames - 1);
}

void FightState::place(const Tables& tables, const std::vector<Obstacle>& decor) {
	const std::uint64_t seed = rng_.next();
	monsters_ = Monsters(world_, tables, decor, seed);
	shown_.assign(monsters_.all.size(), {});
	gone_.assign(monsters_.all.size(), false);
	for (size_t i = 0; i < monsters_.all.size(); i++)
		setUp(i);
}

void FightState::setUp(size_t i) {
	Monster& m = monsters_.all[i];
	const auto it = shapes_.find(m.row->id);
	if (it == shapes_.end() || it->second == nullptr) {
		gone_[i] = true; // no model: an error at enter
		m.state = MonsterState::Dead;
		return;
	}
	Shown& s = shown_[i];
	s.info = it->second;
	s.playback = s.info->SpawnPlayback(rng_);
	m.radius = (s.info->halfX + s.info->halfZ) / 2.f * m.row->size;
	m.recovery = monsterRecovery(*m.row);
}

int FightState::join(const Tables& tables, const std::vector<Joiner>& walkers, int first, const ShapeOf& shapeOf) {
	if (world_.region() == nullptr || walkers.empty())
		return -1;
	memory_[map_].provoked = true;
	const MonsterRow* base = tables.monster("villager");
	if (base == nullptr) {
		LOG_ERROR("fight", "monsters.tsv has no villager row: the villagers cannot fight");
		return -1;
	}
	int firstMonster = -1;
	for (const Joiner& j : walkers) {
		MonsterRow& row = people_[j.npc->id];
		row = *base;
		row.id = "villager:" + j.npc->id;
		row.name = j.npc->name;
		row.model = j.npc->model;
		row.texture = j.npc->texture;
		row.size = j.npc->size;
		row.facingDeg = j.npc->facingDeg;
		std::vector<std::string> errors;
		if (const ModelInfo* info = shapeOf(row, errors))
			shapes_[row.id] = info;
		for (const std::string& e : errors)
			LOG_ERROR("fight", e);
		Monster m;
		m.row = &row;
		m.key = VILLAGER_KEY + j.walker;
		m.x = m.homeX = j.x;
		m.y = j.y;
		m.z = m.homeZ = j.z;
		m.yawDeg = j.yawDeg;
		m.health = row.hp;
		const int i = monsters_.join(m);
		shown_.emplace_back();
		gone_.push_back(false);
		setUp(static_cast<size_t>(i));
		restore(static_cast<size_t>(i));
		if (j.walker == first)
			firstMonster = i;
	}
	return firstMonster;
}

bool FightState::provoked() const {
	const auto it = memory_.find(map_);
	return it != memory_.end() && it->second.provoked;
}

float FightState::targetDistance(const FightParty& p) const {
	if (world_.empty())
		return std::numeric_limits<float>::infinity();
	const PartySpot party = spot(p);
	const int i = monsters_.nearestInView(world_, party, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	return i < 0 ? std::numeric_limits<float>::infinity() : monsters_.distanceTo(party, i);
}

void FightState::remember() {
	if (map_.empty() || world_.empty())
		return;
	Memory& memory = memory_[map_];
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() && shown_[i].info != nullptr)
			memory.dead[m.key] = {m.x, m.y, m.z, m.yawDeg, gone_[i]};
	}
}

void FightState::respawn(const Tables& tables, const std::vector<Obstacle>& decor) {
	memory_.erase(map_);
	missiles_.clear();
	decor_ = decor;
	if (!world_.empty())
		place(tables, decor);
	say("The monsters are back");
}

PartySpot FightState::spot(const FightParty& p) const { return {p.body->x, p.body->feet, p.body->z, p.body->eye()}; }

float FightState::recovering(int member) const {
	const auto m = static_cast<size_t>(member);
	return recovery_[m] <= 0.f ? 0.f : std::clamp(ready_[m] / recovery_[m], 0.f, 1.f);
}

void FightState::update(const Ground& ground, const FightParty& p, float seconds, bool bites) {
	for (float& r : ready_)
		r = std::max(0.f, r - seconds);
	if (world_.empty()) {
		missiles_.clear();
		return;
	}
	const PartySpot party = spot(p);
	for (const MonsterEvent& e : monsters_.update(world_, ground, party, seconds, rng_))
		if (e.kind == MonsterEvent::Kind::Bite && bites)
			bite(p, e.monster);
	flyMissiles(p, seconds);
}

void FightState::readyAll() { ready_ = {}; }

std::vector<int> FightState::strikers() const {
	std::vector<int> out;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (m.alive() && !gone_[i] && m.state == MonsterState::Attack && canAct(m))
			out.push_back(static_cast<int>(i));
	}
	return out;
}

void FightState::strike(const FightParty& p, int i) {
	if (i >= 0 && static_cast<size_t>(i) < monsters_.all.size() && monsters_.all[static_cast<size_t>(i)].alive())
		bite(p, i);
}

void FightState::flyMissiles(const FightParty& p, float seconds) {
	for (Missile& m : missiles_) {
		if (m.spell != nullptr) { // plan magic-normal-spells
			if (!flySpell(p, m, seconds))
				m.left = 0.f;
			continue;
		}
		const float step = std::min(m.left, ARROW_SPEED * seconds);
		m.x += m.dx * step;
		m.y += m.dy * step;
		m.z += m.dz * step;
		m.left -= step;
		if (m.left <= 0.f && m.target >= 0) {
			land(p, m);
			m.target = -1;
		}
	}
	std::erase_if(missiles_, [](const Missile& m) { return m.left <= 0.f; });
}

void FightState::bite(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	Party& party = *p.party;
	const int victim = pickVictim(*p.partyTables, party, rng_);
	if (victim < 0)
		return;
	Character& c = party.members[static_cast<size_t>(victim)];
	sound(FightEvent::Kind::Bite, i);
	if (!rollHit(m.row->attack, armourClass(*p.tables, *p.partyTables, c).total(), rng_)) {
		say(std::format("{} misses {}", m.row->name, c.name));
		return;
	}
	const int damage = std::max(0, rollDice(m.row->damage, rng_));
	loseHealth(c, damage);
	const char* verb = m.row->clips == ClipSet::Villager ? "hits" : "bites"; // a person strikes
	say(std::format("{} {} {} for {}", m.row->name, verb, c.name, damage));
	LOG_INFO("fight", std::format("{} {} {} for {}: health {}", m.row->name, verb, c.name, damage, c.health));
	if (::partyDown(*p.partyTables, party))
		down_ = true;
}

void FightState::died(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	sound(FightEvent::Kind::Die, i);
	const std::array<int, PARTY_SIZE> shares = shareExperience(*p.partyTables, *p.party, m.row->xp);
	const int share = *std::ranges::max_element(shares);
	say(std::format("{} dies: {} experience each", m.row->name, share));
	LOG_INFO("fight", std::format("{} dies: {} experience each", m.row->name, share));
}

void FightState::land(const FightParty& p, const Missile& shot) {
	Monster& m = monsters_.all[static_cast<size_t>(shot.target)];
	const std::string& who = p.party->members[static_cast<size_t>(shot.member)].name;
	if (!m.alive())
		return;
	if (!shot.hits) {
		say(std::format("{} misses {}", who, m.row->name));
		monsters_.hit(world_, shot.target, 0);
		return;
	}
	sound(FightEvent::Kind::ArrowHit);
	strike(p, shot.target, who, "shoots", shot.damage);
}

void FightState::strike(
	const FightParty& p,
	int target,
	const std::string& who,
	const char* verb,
	int damage,
	DamageType type
) {
	const MonsterRow& row = *monsters_.all[static_cast<size_t>(target)].row;
	const int taken = resistedDamage(row, type, damage);
	const int percent = row.resist[static_cast<size_t>(type)];
	if (immune(row, type))
		say(std::format("{} is immune to {} damage", row.name, DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]));
	else if (percent > 0)
		say(std::format("{} {} {} for {} ({} % resisted)", who, verb, row.name, taken, percent));
	else
		say(std::format("{} {} {} for {}", who, verb, row.name, taken));
	if (monsters_.hit(world_, target, taken))
		died(p, target);
}

int FightState::actor(const FightParty& p, int selected) const {
	auto ready = [&](int i) {
		return i >= 0 && i < PARTY_SIZE && ready_[static_cast<size_t>(i)] <= 0.f &&
			   ableToFight(*p.partyTables, p.party->members[static_cast<size_t>(i)]);
	};
	if (ready(selected))
		return selected;
	for (int i = 0; i < PARTY_SIZE; i++)
		if (ready(i))
			return i;
	return -1;
}

bool FightState::attack(const FightParty& p, int& selected, int target, int now) {
	const PartyTables& pt = *p.partyTables;
	Party& party = *p.party;
	const int actor = this->actor(p, selected);
	if (actor < 0 || world_.empty())
		return false;
	const PartySpot party0 = spot(p);
	if (target < 0)
		target = monsters_.nearestInView(world_, party0, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	if (target < 0 || !monsters_.all[static_cast<size_t>(target)].alive())
		return false;
	Character& c = party.members[static_cast<size_t>(actor)];
	Monster& m = monsters_.all[static_cast<size_t>(target)];
	const Blow blow = chooseBlow(*p.tables, c, monsters_.distanceTo(party0, target), m.row->reach);
	if (blow == Blow::None) {
		say(std::format("{} cannot reach the {}", c.name, m.row->name));
		return false;
	}
	const bool hits = rollHit(blowAttack(*p.tables, pt, c, blow), m.row->armour, rng_);
	const int damage = hits ? rollBlowDamage(*p.tables, pt, c, blow, rng_) : 0;
	recovery_[static_cast<size_t>(actor)] = ready_[static_cast<size_t>(actor)] =
		recoverySeconds(*p.tables, pt, c, blow);
	acted_ = actor;
	actedAt_ = now;
	if (blow == Blow::Shot) {
		sound(FightEvent::Kind::Release);
		Missile shot;
		shot.x = party0.x;
		shot.y = party0.eye - 0.2f;
		shot.z = party0.z;
		float tx = m.x - shot.x, ty = m.y + m.row->size * 0.3f - shot.y, tz = m.z - shot.z;
		const float d = std::sqrt(tx * tx + ty * ty + tz * tz);
		if (!hits) { // it flies past
			tx += -tz * MISS_SPREAD * (rng_.chance(0.5f) ? 1.f : -1.f);
			ty += d * MISS_SPREAD * 0.5f;
		}
		const float len = std::sqrt(tx * tx + ty * ty + tz * tz);
		shot.dx = tx / len;
		shot.dy = ty / len;
		shot.dz = tz / len;
		shot.left = hits ? d : std::min(d * 1.5f, CombatTuning::SHOT_RANGE);
		shot.target = target;
		shot.member = actor;
		shot.damage = damage;
		shot.hits = hits;
		missiles_.push_back(shot);
		return true;
	}
	sound(FightEvent::Kind::Swing);
	if (!hits) {
		say(std::format("{} misses {}", c.name, m.row->name));
		monsters_.hit(world_, target, 0);
		return true;
	}
	sound(FightEvent::Kind::Hit);
	strike(p, target, c.name, "hits", damage);
	return true;
}

int FightState::pick(const ViewRay& ray) const {
	int best = -1;
	float bestT = std::numeric_limits<float>::max();
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (gone_[i] || (!m.alive() && !m.corpse()))
			continue;
		// A sphere round its body: lower and flatter for a corpse.
		const float r = std::max(m.radius, m.row->size * (m.alive() ? 0.45f : 0.35f));
		const float cx = m.x - ray.x, cy = m.y + (m.alive() ? m.row->size * 0.4f : 0.2f) - ray.y, cz = m.z - ray.z;
		const float t = cx * ray.dx + cy * ray.dy + cz * ray.dz;
		if (t <= 0.f || t >= bestT)
			continue;
		const float px = cx - ray.dx * t, py = cy - ray.dy * t, pz = cz - ray.dz * t;
		if (px * px + py * py + pz * pz <= r * r) {
			best = static_cast<int>(i);
			bestT = t;
		}
	}
	return best;
}

int FightState::corpseInReach(const FightParty& p) const {
	const PartySpot party = spot(p);
	int best = -1;
	float bestD = LOOT_REACH;
	for (size_t i = 0; i < monsters_.all.size(); i++)
		if (monsters_.all[i].corpse() && !gone_[i] && monsters_.distanceTo(party, static_cast<int>(i)) <= bestD) {
			best = static_cast<int>(i);
			bestD = monsters_.distanceTo(party, best);
		}
	return best;
}

bool FightState::cleared(const std::vector<std::string>& ids) const {
	bool any = false;
	for (const Monster& m : monsters_.all) {
		if (m.key >= VILLAGER_KEY || (!ids.empty() && !std::ranges::contains(ids, m.row->id)))
			continue;
		if (m.alive())
			return false;
		any = true;
	}
	return any;
}

bool FightState::isCorpse(int i) const { return monsters_.all[static_cast<size_t>(i)].corpse(); }

void FightState::loot(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	if (!m.corpse() || gone_[static_cast<size_t>(i)])
		return;
	if (monsters_.distanceTo(spot(p), i) > LOOT_REACH) {
		say(std::format("The {} is too far", m.row->name));
		return;
	}
	Party& party = *p.party;
	const int gold = std::max(0, rollDice(m.row->gold, rng_));
	party.gold += gold;
	gone_[static_cast<size_t>(i)] = true;
	sound(FightEvent::Kind::Coins);
	say(gold > 0 ? std::format("{} gold from the {}", gold, m.row->name)
				 : std::format("The {} had nothing", m.row->name));
}

void FightState::killNearest(const FightParty& p) {
	const PartySpot party = spot(p);
	int best = -1;
	float bestD = std::numeric_limits<float>::max();
	for (size_t i = 0; i < monsters_.all.size(); i++)
		if (monsters_.all[i].alive() && monsters_.distanceTo(party, static_cast<int>(i)) < bestD) {
			best = static_cast<int>(i);
			bestD = monsters_.distanceTo(party, best);
		}
	if (best < 0)
		return;
	monsters_.kill(best);
	died(p, best);
}

void FightState::addObstacles(std::vector<Obstacle>& out) const {
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() || shown_[i].info == nullptr)
			continue;
		const ModelInfo& info = *shown_[i].info;
		const float yaw = m.yawDeg + m.row->facingDeg;
		if (!m.row->box.solid)
			continue;
		if (!m.row->box.boxes.empty()) {
			for (const CollisionBox& box : m.row->box.boxes)
				out.push_back({box, m.x, m.y, m.z, yaw, true, false});
			continue;
		}
		const CollisionBox box =
			boxOfExtents(-info.halfX, info.halfX, -info.halfZ, info.halfZ, info.referenceTop, m.row->size);
		out.push_back({box, m.x, m.y, m.z, yaw, true, false});
	}
}

int FightState::alive() const {
	return static_cast<int>(std::ranges::count_if(monsters_.all, [](const Monster& m) { return m.alive(); }));
}

int FightState::corpses() const {
	int n = 0;
	for (size_t i = 0; i < monsters_.all.size(); i++)
		n += !monsters_.all[i].alive() && !gone_[i] ? 1 : 0;
	return n;
}

bool FightState::enemyNear(float x, float z, float distance) const {
	return hostile() > 0 || std::ranges::any_of(monsters_.all, [&](const Monster& m) {
			   return m.alive() && m.hostile && std::hypot(m.x - x, m.z - z) <= distance;
		   });
}

int FightState::hostile() const {
	return static_cast<int>(std::ranges::count_if(monsters_.all, [](const Monster& m) {
		return m.state == MonsterState::Chase || m.state == MonsterState::Attack;
	}));
}

// --- Magic (plan magic-normal-spells, design.md Magic) ---

namespace {

constexpr float SPELL_STEP = 0.25f; // metres: a spell's missile tests its way in steps this long
constexpr float GRAVITY = 14.f; // metres a second a second, on a spark
constexpr float SPARK_RADIUS = 0.35f; // a spark hovers this high over the floor (its glow clear of the ground)
constexpr float SPARK_BOUNCE = 0.45f; // the share of its fall's speed a spark keeps up off the ground
constexpr float SPARK_GRIP = 0.65f; // the share of its speed ahead it keeps at a bounce
constexpr float SPARK_DRAG = 6.f; // metres a second a second it slows rolling on the ground
constexpr float SPARK_JITTER_DEG = 4.f; // a spark's throw strays this much off its place in the fan
constexpr float HIT_SLACK = 0.25f; // metres past a monster's radius a spell's missile hits it

} // namespace

bool FightState::blocked(float ax, float ay, float az, float bx, float by, float bz) const {
	if (!world_.empty() && !world_.clear(ax, ay, az, bx, by, bz))
		return true;
	return std::ranges::any_of(decor_, [&](const Obstacle& o) {
		return o.blocks && by >= o.y && by <= o.top() && o.contains(bx, bz);
	});
}

bool FightState::cast(const FightParty& p, int member, const SpellRow& spell, int monster, int character, int now) {
	if (member < 0 || member >= PARTY_SIZE)
		return false;
	const auto who = static_cast<size_t>(member);
	Character& c = p.party->members[who];
	const CastCheck check = canCast(*p.partyTables, c, spell, ready_[who] > 0.f);
	if (check != CastCheck::Ok) {
		say(castRefusal(c, spell, check));
		return false;
	}
	const PartySpot party = spot(p);
	if (spell.target == SpellTarget::Monster) {
		if (monster < 0 && !world_.empty())
			monster = monsters_.nearestInView(world_, party, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
		if (monster < 0 || !monsters_.all[static_cast<size_t>(monster)].alive()) {
			say(std::format("{}: no monster in view", spell.name));
			return false;
		}
	}
	const SkillLevel known = schoolSkill(c, spell.school);
	if (spell.target == SpellTarget::Character && !wholeParty(spell, known.rank) &&
		(character < 0 || character >= PARTY_SIZE)) {
		say(std::format("{}: on whom?", spell.name));
		return false;
	}
	c.mana -= spell.mana;
	recovery_[who] = ready_[who] = spellRecovery(*p.tables, *p.partyTables, c, spell);
	acted_ = member;
	actedAt_ = now;
	sound(FightEvent::Kind::Cast);
	LOG_INFO("fight", std::format("{} casts {} (mana {} left)", c.name, spell.name, c.mana));
	switch (spell.effect) {
	case SpellEffect::Bolt: {
		const Monster& m = monsters_.all[static_cast<size_t>(monster)];
		Missile bolt;
		bolt.x = party.x;
		bolt.y = party.eye - 0.2f;
		bolt.z = party.z;
		const float tx = m.x - bolt.x, ty = m.y + m.row->size * 0.4f - bolt.y, tz = m.z - bolt.z;
		const float d = std::max(std::sqrt(tx * tx + ty * ty + tz * tz), 0.01f);
		bolt.dx = tx / d;
		bolt.dy = ty / d;
		bolt.dz = tz / d;
		bolt.left = CombatTuning::SHOT_RANGE * 1.5f;
		bolt.target = monster;
		bolt.member = member;
		bolt.damage = rollAmount(spell, known, 0, rng_);
		bolt.hits = true;
		bolt.spell = &spell;
		missiles_.push_back(bolt);
		break;
	}
	case SpellEffect::Sparks:
		castSparks(p, member, spell, known);
		break;
	case SpellEffect::Tremor:
		castTremor(p, member, spell, known);
		break;
	case SpellEffect::TurnUndead:
		castTurnUndead(p, member, spell, known);
		break;
	default:
		say(castOnParty(*p.tables, *p.partyTables, *p.party, member, character, spell, p.minutes, rng_).text);
		break;
	}
	return true;
}

void FightState::castSparks(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const int balls = static_cast<int>(spell.size[static_cast<size_t>(known.rank)].value_or(3.f));
	const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f;
	const auto unit = [&] { return static_cast<float>(rng_.below(1001)) / 1000.f; }; // 0 to 1
	for (int i = 0; i < balls; i++) {
		const float share = balls > 1 ? static_cast<float>(i) / static_cast<float>(balls - 1) - 0.5f : 0.f;
		const float jitter = (unit() * 2.f - 1.f) * SPARK_JITTER_DEG;
		const float a = yaw + (share * SPARK_FAN_DEG + jitter) * std::numbers::pi_v<float> / 180.f;
		const float speed = SPARK_SPEED * (0.85f + 0.3f * unit());
		Missile spark;
		spark.x = party.x;
		spark.y = party.eye - 0.4f;
		spark.z = party.z;
		spark.dx = -std::sin(a) * speed;
		spark.dy = SPARK_UP;
		spark.dz = -std::cos(a) * speed;
		spark.left = 1.f; // gone at 0
		spark.member = member;
		spark.damage = rollAmount(spell, known, 0, rng_);
		spark.hits = true;
		spark.spell = &spell;
		spark.life = SPARK_LIFE;
		missiles_.push_back(spark);
	}
}

void FightState::castTremor(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const float radius = spell.size[static_cast<size_t>(known.rank)].value_or(4.f);
	const std::string who = p.party->members[static_cast<size_t>(member)].name + "'s " + spell.name;
	int shaken = 0;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() || m.aloft || monsters_.distanceTo(party, static_cast<int>(i)) > radius)
			continue; // the flyers feel nothing
		shaken++;
		sound(FightEvent::Kind::SpellHit);
		strike(p, static_cast<int>(i), who, "shakes", rollAmount(spell, known, 0, rng_), schoolDamage(spell.school));
	}
	if (shaken == 0)
		say(std::format("{}: no monster on the ground within {:.0f} m", who, radius));
}

void FightState::castTurnUndead(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const std::string who = p.party->members[static_cast<size_t>(member)].name + "'s " + spell.name;
	const float seconds = static_cast<float>(lengthMinutes(spell, known)) / GAME_MINUTES_PER_REAL_SECOND;
	const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(TURN_HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int turned = 0;
	for (size_t at = 0; at < monsters_.all.size(); at++) {
		const auto i = static_cast<int>(at);
		const Monster& m = monsters_.all[at];
		if (!m.alive() || !m.row->undead || monsters_.distanceTo(party, i) > CombatTuning::SHOT_RANGE)
			continue;
		const float dx = m.x - party.x, dz = m.z - party.z, d = std::max(std::hypot(dx, dz), 0.01f);
		if ((dx * aheadX + dz * aheadZ) < cosHalf * d ||
			!world_.clear(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z))
			continue; // not in sight
		if (known.rank == Rank::Normal && m.health < m.row->hp)
			continue; // normal: only those the party has not hurt yet
		if (spell.amount[static_cast<size_t>(known.rank)].set) { // master up: it burns them first
			sound(FightEvent::Kind::SpellHit);
			strike(p, i, who, "burns", rollAmount(spell, known, 0, rng_), schoolDamage(spell.school));
			if (!m.alive())
				continue;
		}
		Monster& mm = monsters_.all[at];
		mm.setCondition(MonsterCondition::Turned, seconds); // the spell's own damage does not end it: set after
		mm.state = MonsterState::Flee;
		turned++;
	}
	say(turned > 0 ? std::format("{}: {} undead flee{}", who, turned, turned == 1 ? "s" : "")
				   : std::format("{}: no undead in sight", who));
}

bool FightState::flySpell(const FightParty& p, Missile& m, float seconds) {
	if (m.spell->effect == SpellEffect::Sparks)
		return flySpark(p, m, seconds);
	const SpellRow& spell = *m.spell;
	const std::string who = p.party->members[static_cast<size_t>(m.member)].name + "'s " + spell.name;
	const float step = std::min(m.left, SPELL_SPEED * seconds);
	const int steps = std::max(1, static_cast<int>(std::ceil(step / SPELL_STEP)));
	const float sub = step / static_cast<float>(steps);
	for (int k = 0; k < steps; k++) { // a bolt never misses: it steers to its target as it moves
		const Monster& t = monsters_.all[static_cast<size_t>(m.target)];
		if (!t.alive())
			return false; // it died before: the bolt fades
		const float tx = t.x - m.x, ty = t.y + t.row->size * 0.4f - m.y, tz = t.z - m.z;
		const float d = std::max(std::sqrt(tx * tx + ty * ty + tz * tz), 0.01f);
		m.dx = tx / d;
		m.dy = ty / d;
		m.dz = tz / d;
		const float nx = m.x + m.dx * sub, ny = m.y + m.dy * sub, nz = m.z + m.dz * sub;
		if (blocked(m.x, m.y, m.z, nx, ny, nz)) {
			say(who + " is stopped by something in the way");
			return false;
		}
		m.x = nx;
		m.y = ny;
		m.z = nz;
		m.left -= sub;
		if (std::hypot(t.x - m.x, t.z - m.z) <= t.radius + HIT_SLACK && m.y >= t.y - HIT_SLACK &&
			m.y <= t.y + t.row->size + HIT_SLACK) {
			sound(FightEvent::Kind::SpellHit);
			strike(p, m.target, who, "hits", m.damage, schoolDamage(spell.school));
			return false;
		}
		if (m.left <= 0.f)
			return false;
	}
	return true;
}

bool FightState::flySpark(const FightParty& p, Missile& m, float seconds) {
	const SpellRow& spell = *m.spell;
	m.life -= seconds;
	if (m.life <= 0.f)
		return false; // unused: it fades
	const auto goesOff = [&] { // the first monster near takes it
		for (size_t i = 0; i < monsters_.all.size(); i++) {
			const Monster& o = monsters_.all[i];
			if (!o.alive() || std::hypot(o.x - m.x, o.z - m.z) > o.radius + SPARK_REACH || m.y < o.y - SPARK_REACH ||
				m.y > o.y + o.row->size + SPARK_REACH)
				continue;
			sound(FightEvent::Kind::SpellHit);
			const std::string who = p.party->members[static_cast<size_t>(m.member)].name + "'s " + spell.name;
			strike(p, static_cast<int>(i), who, "hits", m.damage, schoolDamage(spell.school));
			return true;
		}
		return false;
	};
	if (m.resting)
		return !goesOff();
	const float speed = std::sqrt(m.dx * m.dx + m.dy * m.dy + m.dz * m.dz);
	const int steps = std::max(1, static_cast<int>(std::ceil(speed * seconds / SPELL_STEP)));
	const float dt = seconds / static_cast<float>(steps);
	for (int k = 0; k < steps; k++) {
		m.dy -= GRAVITY * dt;
		const float nx = m.x + m.dx * dt, nz = m.z + m.dz * dt;
		float ny = m.y + m.dy * dt;
		if (blocked(m.x, m.y, m.z, nx, ny, nz)) { // off a wall: back along the axis that was blocked
			if (!blocked(m.x, m.y, m.z, m.x - m.dx * dt, m.y, m.z + m.dz * dt))
				m.dx = -m.dx * SPARK_GRIP;
			else if (!blocked(m.x, m.y, m.z, m.x + m.dx * dt, m.y, m.z - m.dz * dt))
				m.dz = -m.dz * SPARK_GRIP;
			else {
				m.dx = -m.dx * SPARK_GRIP;
				m.dz = -m.dz * SPARK_GRIP;
			}
			continue;
		}
		const float floor = world_.floorAt(nx, std::max(ny, m.y) + 0.5f, nz) + SPARK_RADIUS;
		if (ny <= floor) { // the ground: a bounce, or it rolls on
			ny = floor;
			if (m.dy < -1.f) {
				m.dy = -m.dy * SPARK_BOUNCE;
				m.dx *= SPARK_GRIP;
				m.dz *= SPARK_GRIP;
			} else {
				m.dy = 0.f;
				const float ahead = std::hypot(m.dx, m.dz);
				const float slower = std::max(0.f, ahead - SPARK_DRAG * dt);
				m.dx = ahead > 0.f ? m.dx * slower / ahead : 0.f;
				m.dz = ahead > 0.f ? m.dz * slower / ahead : 0.f;
				if (slower < 0.3f)
					m.resting = true;
			}
		}
		m.x = nx;
		m.y = ny;
		m.z = nz;
		if (goesOff())
			return false;
		if (m.resting)
			break;
	}
	return true;
}
