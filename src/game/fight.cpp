#include "fight.h"
#include "../core/logger.h"
#include "../render/gl/matrix_stack.h"
#include "../render/lighting.h"
#include "../rules/character_stats.h"
#include "../rules/combat.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <limits>
#include <numbers>

namespace {

constexpr float ARROW_SPEED = 40.f; // metres a second
constexpr float ARROW_LENGTH = 0.8f; // metres
constexpr float MISS_SPREAD = 0.15f; // a missing shot flies this far off (a share of the way), sideways and up
constexpr float HURT_TINT[3] = {1.f, 0.45f, 0.45f};

float degrees(float radians) { return radians * 180.f / std::numbers::pi_v<float>; }

ModelState clipOf(MonsterState s) {
	switch (s) {
	case MonsterState::Idle:
		return ModelState::Idle;
	case MonsterState::Attack:
		return ModelState::Attack;
	case MonsterState::Dead:
		return ModelState::Die;
	case MonsterState::Wander:
	case MonsterState::Chase:
	case MonsterState::Flee:
	case MonsterState::Home:
		return ModelState::Move;
	}
	return ModelState::Idle;
}

} // namespace

// A model's clips (plan fast-loading): shared by the rows that use the same model and clip set, whatever their texture.
struct Fight::Shape {
	ModelInfo info;
	ClipModels clips;
};

struct Fight::Look {
	std::shared_ptr<Shape> shape;
	Texture texture;
	Sound bite, die;
};

Fight::Fight(bool sound, std::uint64_t seed) : sound_(sound), rng_(seed) {
	if (!sound_)
		return;
	swing_.Load(MEDIA_DIR "sounds/items/sword_swing.wav");
	hit_.Load(MEDIA_DIR "sounds/items/sword_hit.wav");
	release_.Load(MEDIA_DIR "sounds/items/bow_release.wav");
	arrowHit_.Load(MEDIA_DIR "sounds/items/arrow_hit.wav");
	coins_.Load(MEDIA_DIR "sounds/items/amulet.wav");
}

Fight::~Fight() = default;

void Fight::enter(
	const Region* region,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	const std::string& map,
	std::vector<std::string>& errors
) {
	remember();
	region_ = region;
	map_ = map;
	missiles_.clear();
	monsters_ = Monsters{};
	shown_.clear();
	gone_.clear();
	if (region_ == nullptr)
		return;
	for (const PlacedMonster& p : region_->text.monsters)
		if (const MonsterRow* row = tables.monster(p.id); row != nullptr)
			lookFor(*row, errors);
	if (!arrow_) {
		arrow_ = std::make_unique<AnimatedModel>();
		if (arrow_->Load(MEDIA_DIR "models/items/arrow.md3") != 0) {
			arrowTexture_.LoadPNG(MEDIA_DIR "textures/items/arrow.png");
			arrow_->BindTexture(arrowTexture_.ID());
			arrow_->Centrify();
			arrow_->Compile();
		} else
			arrow_.reset();
	}
	place(tables, decor);
	for (size_t i = 0; i < monsters_.all.size(); i++)
		restore(i);
}

Fight::Look* Fight::lookFor(const MonsterRow& row, std::vector<std::string>& errors) {
	if (const auto it = looks_.find(row.id); it != looks_.end())
		return it->second.get();
	auto look = std::make_unique<Look>();
	const std::string folder = modelFolder(row.clips);
	const std::string name = folder + "/" + row.model;
	const std::string shapeKey = name + "#" + std::to_string(static_cast<int>(row.clips));
	std::shared_ptr<Shape>& shape = shapes_[shapeKey];
	if (!shape) {
		shape = std::make_shared<Shape>();
		ClipMeshes meshes;
		if (!LoadClips(name.c_str(), clipFiles(row.clips), shape->info, &meshes)) {
			shapes_.erase(shapeKey);
			errors.push_back("no model media/models/" + name);
			return nullptr;
		}
		MakeClipModels(shape->info, std::move(meshes), shape->clips);
	}
	look->shape = shape;
	look->texture.LoadPNG((MEDIA_DIR "textures/" + folder + "/" + row.texture + ".png").c_str());
	if (sound_) {
		const std::string sounds = MEDIA_DIR "sounds/monsters/" + row.model;
		if (std::filesystem::exists(sounds + "_att.wav"))
			look->bite.Load((sounds + "_att.wav").c_str());
		if (std::filesystem::exists(sounds + "_die.wav"))
			look->die.Load((sounds + "_die.wav").c_str());
	}
	return (looks_[row.id] = std::move(look)).get();
}

void Fight::restore(size_t i) {
	const auto it = memory_.find(map_);
	if (it == memory_.end())
		return;
	Monster& m = monsters_.all[i];
	const auto dead = it->second.dead.find(m.key);
	if (dead == it->second.dead.end() || shown_[i].look == nullptr)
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
	const ModelState die = s.look->shape->info.Shown(ModelState::Die);
	s.playback[static_cast<size_t>(die)].frame = static_cast<float>(s.look->shape->info.Clip(die).frames - 1);
}

void Fight::place(const Tables& tables, const std::vector<Obstacle>& decor) {
	const std::uint64_t seed = rng_.next();
	monsters_ = Monsters(*region_, tables, decor, seed);
	shown_.assign(monsters_.all.size(), {});
	gone_.assign(monsters_.all.size(), false);
	for (size_t i = 0; i < monsters_.all.size(); i++)
		setUp(i);
}

void Fight::setUp(size_t i) {
	Monster& m = monsters_.all[i];
	const auto it = looks_.find(m.row->id);
	if (it == looks_.end()) {
		gone_[i] = true; // no model: an error at enter
		m.state = MonsterState::Dead;
		return;
	}
	Shown& s = shown_[i];
	s.look = it->second.get();
	s.playback = s.look->shape->info.SpawnPlayback(rng_);
	const ModelInfo& info = s.look->shape->info;
	m.radius = (info.halfX + info.halfZ) / 2.f * m.row->size;
	m.recovery = monsterRecovery(*m.row);
}

int Fight::join(const Tables& tables, const std::vector<Joiner>& walkers, int first) {
	if (region_ == nullptr || walkers.empty())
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
		lookFor(row, errors);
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

bool Fight::provoked() const {
	const auto it = memory_.find(map_);
	return it != memory_.end() && it->second.provoked;
}

float Fight::targetDistance(const FightParty& p) const {
	if (region_ == nullptr)
		return std::numeric_limits<float>::infinity();
	const PartySpot party = spot(p);
	const int i = monsters_.nearestInView(*region_, party, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	return i < 0 ? std::numeric_limits<float>::infinity() : monsters_.distanceTo(party, i);
}

void Fight::remember() {
	if (map_.empty() || region_ == nullptr)
		return;
	Memory& memory = memory_[map_];
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() && shown_[i].look != nullptr)
			memory.dead[m.key] = {m.x, m.y, m.z, m.yawDeg, gone_[i]};
	}
}

void Fight::respawn(const Tables& tables, const std::vector<Obstacle>& decor) {
	memory_.erase(map_);
	missiles_.clear();
	if (region_ != nullptr)
		place(tables, decor);
	ui::message("The monsters are back");
}

PartySpot Fight::spot(const FightParty& p) const { return {p.body->x, p.body->feet, p.body->z, p.body->eye()}; }

float Fight::recovering(int member) const {
	const auto m = static_cast<size_t>(member);
	return recovery_[m] <= 0.f ? 0.f : std::clamp(ready_[m] / recovery_[m], 0.f, 1.f);
}

void Fight::update(const Ground& ground, const FightParty& p, float seconds) {
	for (float& r : ready_)
		r = std::max(0.f, r - seconds);
	if (region_ == nullptr)
		return;
	const PartySpot party = spot(p);
	for (const MonsterEvent& e : monsters_.update(*region_, ground, party, seconds, rng_))
		if (e.kind == MonsterEvent::Kind::Bite)
			bite(p, e.monster);
	for (Missile& m : missiles_) {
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

void Fight::bite(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	Party& party = *p.party;
	const int victim = pickVictim(*p.partyTables, party, rng_);
	if (victim < 0)
		return;
	Character& c = party.members[static_cast<size_t>(victim)];
	shown_[static_cast<size_t>(i)].look->bite.Play(0.7f);
	if (!rollHit(m.row->attack, armourClass(*p.tables, *p.partyTables, c).total(), rng_)) {
		ui::message(std::format("{} misses {}", m.row->name, c.name));
		return;
	}
	const int damage = std::max(0, rollDice(m.row->damage, rng_));
	loseHealth(c, damage);
	const char* verb = m.row->clips == ClipSet::Villager ? "hits" : "bites"; // a person strikes
	ui::message(std::format("{} {} {} for {}", m.row->name, verb, c.name, damage));
	LOG_INFO("fight", std::format("{} {} {} for {}: health {}", m.row->name, verb, c.name, damage, c.health));
	if (::partyDown(*p.partyTables, party))
		down_ = true;
}

void Fight::died(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	shown_[static_cast<size_t>(i)].look->die.Play(0.8f);
	const std::array<int, PARTY_SIZE> shares = shareExperience(*p.partyTables, *p.party, m.row->xp);
	const int share = *std::ranges::max_element(shares);
	ui::message(std::format("{} dies: {} experience each", m.row->name, share));
	LOG_INFO("fight", std::format("{} dies: {} experience each", m.row->name, share));
}

void Fight::land(const FightParty& p, const Missile& shot) {
	Monster& m = monsters_.all[static_cast<size_t>(shot.target)];
	const std::string& who = p.party->members[static_cast<size_t>(shot.member)].name;
	if (!m.alive())
		return;
	if (!shot.hits) {
		ui::message(std::format("{} misses {}", who, m.row->name));
		monsters_.hit(*region_, shot.target, 0);
		return;
	}
	arrowHit_.Play(0.7f);
	ui::message(std::format("{} shoots {} for {}", who, m.row->name, shot.damage));
	if (monsters_.hit(*region_, shot.target, shot.damage))
		died(p, shot.target);
}

bool Fight::attack(const FightParty& p, int& selected, int target, int now) {
	const PartyTables& pt = *p.partyTables;
	Party& party = *p.party;
	auto ready = [&](int i) {
		return i >= 0 && ready_[static_cast<size_t>(i)] <= 0.f &&
			   ableToFight(pt, party.members[static_cast<size_t>(i)]);
	};
	int actor = ready(selected) ? selected : -1;
	for (int i = 0; i < PARTY_SIZE && actor < 0; i++)
		if (ready(i))
			actor = i;
	if (actor < 0 || region_ == nullptr)
		return false;
	const PartySpot party0 = spot(p);
	if (target < 0)
		target = monsters_.nearestInView(*region_, party0, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	if (target < 0 || !monsters_.all[static_cast<size_t>(target)].alive())
		return false;
	Character& c = party.members[static_cast<size_t>(actor)];
	Monster& m = monsters_.all[static_cast<size_t>(target)];
	const Blow blow = chooseBlow(*p.tables, c, monsters_.distanceTo(party0, target), m.row->reach);
	if (blow == Blow::None) {
		ui::message(std::format("{} cannot reach the {}", c.name, m.row->name));
		return false;
	}
	const bool hits = rollHit(blowAttack(*p.tables, pt, c, blow), m.row->armour, rng_);
	const int damage = hits ? rollBlowDamage(*p.tables, pt, c, blow, rng_) : 0;
	recovery_[static_cast<size_t>(actor)] = ready_[static_cast<size_t>(actor)] =
		recoverySeconds(*p.tables, pt, c, blow);
	acted_ = actor;
	actedAt_ = now;
	if (blow == Blow::Shot) {
		release_.Play(0.7f);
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
	swing_.Play(0.7f);
	if (!hits) {
		ui::message(std::format("{} misses {}", c.name, m.row->name));
		monsters_.hit(*region_, target, 0);
		return true;
	}
	hit_.Play(0.7f);
	ui::message(std::format("{} hits {} for {}", c.name, m.row->name, damage));
	if (monsters_.hit(*region_, target, damage))
		died(p, target);
	return true;
}

int Fight::pick(const ViewRay& ray) const {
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

int Fight::corpseInReach(const FightParty& p) const {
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

bool Fight::isCorpse(int i) const { return monsters_.all[static_cast<size_t>(i)].corpse(); }

void Fight::loot(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	if (!m.corpse() || gone_[static_cast<size_t>(i)])
		return;
	if (monsters_.distanceTo(spot(p), i) > LOOT_REACH) {
		ui::message(std::format("The {} is too far", m.row->name));
		return;
	}
	Party& party = *p.party;
	const int gold = std::max(0, rollDice(m.row->gold, rng_));
	party.gold += gold;
	gone_[static_cast<size_t>(i)] = true;
	coins_.Play(0.6f);
	ui::message(
		gold > 0 ? std::format("{} gold from the {}", gold, m.row->name)
				 : std::format("The {} had nothing", m.row->name)
	);
}

void Fight::killNearest(const FightParty& p) {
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

void Fight::show(size_t i) const {
	const Monster& m = monsters_.all[i];
	const Shown& s = shown_[i];
	const ModelState shown = s.look->shape->info.Shown(s.state);
	const AnimatedModel* clip = s.look->shape->clips[static_cast<size_t>(shown)].get();
	if (clip == nullptr)
		return;
	gMv.push();
	gMv.translate(m.x, m.y, m.z);
	gMv.rotate(m.yawDeg + m.row->facingDeg, 0.f, 1.f, 0.f);
	gMv.scale(m.row->size, m.row->size, m.row->size);
	if (m.hurt > 0.f)
		Lighting::batch().colour(HURT_TINT[0], HURT_TINT[1], HURT_TINT[2], 1.f);
	clip->Show(s.playback[static_cast<size_t>(shown)], s.look->texture.ID());
	if (m.hurt > 0.f)
		Lighting::batch().colour(1.f, 1.f, 1.f, 1.f);
	gMv.pop();
}

void Fight::castShadows(float eyeX, float eyeZ, float range) const {
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!gone_[i] && shown_[i].look != nullptr && std::hypot(m.x - eyeX, m.z - eyeZ) < range)
			show(i);
	}
}

void Fight::draw(float eyeX, float eyeZ, float aheadX, float aheadZ) {
	constexpr float BEHIND = 12.f;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		Shown& s = shown_[i];
		if (gone_[i] || s.look == nullptr)
			continue;
		const ModelInfo& info = s.look->shape->info;
		info.Enter(s.state, clipOf(m.state), s.playback);
		info.Advance(s.state, s.playback);
		if ((m.x - eyeX) * aheadX + (m.z - eyeZ) * aheadZ < -BEHIND)
			continue;
		show(i);
	}
	if (!arrow_)
		return;
	for (const Missile& m : missiles_) {
		gMv.push();
		gMv.translate(m.x, m.y, m.z);
		gMv.rotate(degrees(std::atan2(m.dx, m.dz)), 0.f, 1.f, 0.f);
		// The model lies along its y: turned onto the flight, up or down by its slope.
		gMv.rotate(90.f - degrees(std::asin(std::clamp(m.dy, -1.f, 1.f))), 1.f, 0.f, 0.f);
		gMv.scale(ARROW_LENGTH, ARROW_LENGTH, ARROW_LENGTH);
		arrow_->Show(AnimPlayback{}, arrowTexture_.ID());
		gMv.pop();
	}
}

void Fight::addObstacles(std::vector<Obstacle>& out) const {
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() || shown_[i].look == nullptr)
			continue;
		const ModelInfo& info = shown_[i].look->shape->info;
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

void Fight::minimapDots(std::vector<ui::Point>& out) const {
	for (const Monster& m : monsters_.all)
		if (m.alive())
			out.push_back({m.x, m.z});
}

int Fight::alive() const {
	return static_cast<int>(std::ranges::count_if(monsters_.all, [](const Monster& m) { return m.alive(); }));
}

int Fight::corpses() const {
	int n = 0;
	for (size_t i = 0; i < monsters_.all.size(); i++)
		n += !monsters_.all[i].alive() && !gone_[i] ? 1 : 0;
	return n;
}

bool Fight::enemyNear(float x, float z, float distance) const {
	return hostile() > 0 || std::ranges::any_of(monsters_.all, [&](const Monster& m) {
			   return m.alive() && m.hostile && std::hypot(m.x - x, m.z - z) <= distance;
		   });
}

int Fight::hostile() const {
	return static_cast<int>(std::ranges::count_if(monsters_.all, [](const Monster& m) {
		return m.state == MonsterState::Chase || m.state == MonsterState::Attack;
	}));
}
