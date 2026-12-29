#include "fight_state.h"
#include "loot.h"
#include "afflictions.h"
#include "character_stats.h"
#include "combat.h"
#include "damage.h"
#include "hirelings.h"
#include "item.h"
#include "weapon_ranks.h"
#include "../core/logger.h"
#include "../world/map_lines.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <utility>

namespace {

constexpr float SHOULDER = 0.8f; // of its height: where a monster's arrow leaves (plan village-guards)...
constexpr float SPELL_FROM = 0.6f; // of its model's height: where its spell leaves it (plan monster-spells)
constexpr float ARROW_UNDER_EYE = 0.3f; // metres: ...and where it comes, under the view
constexpr float ARROW_SPEED = 40.f; // metres a second
constexpr float FIGHT_NEAR = 40.f; // metres from the party a fight of monsters is heard, told of and has its turns
constexpr float MISS_SPREAD = 0.15f; // a missing shot flies this far off (a share of the way), sideways and up
constexpr float SECOND_ARROW =
	0.15f; // metres beside the first, a bow master's second arrow (plan weapon-armour-ranks)...
constexpr float SECOND_ARROW_DEG = 3.f; // ...and how far it turns off a free shot's line
constexpr float BOW_DROP = 0.2f; // metres under the eye an arrow starts
// A free shot (plan free-shot).
constexpr float FREE_STEP = 0.1f; // metres: it tests its way for the ground and the monsters in steps this long
constexpr float FREE_FALL = 40.f; // metres a second a second, once past SHOT_RANGE
constexpr float FREE_FALL_MAX = 100.f; // metres it falls at most: then it is gone
constexpr float FREE_SLACK = 0.1f; // metres past a monster's body it still hits
constexpr float STUCK_BACK = 0.65f; // metres its tail keeps off what it sticks in (the model is 0.8 long, fight.cpp)

} // namespace

std::optional<std::string> clickRefusal(const MonsterRow& row) {
	if (row.temper != Temper::Timid)
		return std::nullopt;
	return row.name + " can't talk";
}

std::vector<FightEvent> FightState::takeEvents() { return std::exchange(events_, {}); }

void FightState::say(std::string text) { events_.push_back({FightEvent::Kind::Message, -1, std::move(text)}); }

void FightState::sound(FightEvent::Kind kind, int monster) { events_.push_back({kind, monster, {}}); }

void FightState::enter(
	const MonsterGround& world,
	const Tables& tables,
	const std::vector<Obstacle>& decor,
	const MapState& state,
	const ShapeOf& shapeOf,
	std::vector<std::string>& errors
) {
	world_ = world;
	kills_ = state.kills;
	wasting_ = state.wasting;
	provoked_ = state.provoked;
	missiles_.clear();
	flares_.clear();
	prey_.clear();
	decor_ = decor;
	monsters_ = Monsters{};
	shown_.clear();
	gone_.clear();
	carried_.clear();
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
	Monster& m = monsters_.all[i];
	const auto dead = kills_.find(m.key);
	if (dead == kills_.end() || shown_[i].info == nullptr) {
		if (const auto w = wasting_.find(m.key); w != wasting_.end() && m.alive()) { // plan alchemy-elements
			m.waste = w->second.amount;
			m.setCondition(MonsterCondition::Wasting, w->second.seconds);
		}
		return;
	}
	// The kills remembered: their corpses where they fell, the looted ones gone (MM6's way).
	monsters_.kill(static_cast<int>(i));
	m.timer = 0.f;
	m.x = dead->second.x;
	m.y = dead->second.y;
	m.z = dead->second.z;
	world_.keepIn(m.x, m.z); // an older save's past the walk limit (plan region-borders)
	m.yawDeg = dead->second.yawDeg;
	gone_[i] = dead->second.looted;
	carried_[i] = {dead->second.item, dead->second.emptied};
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
	carried_.assign(monsters_.all.size(), {});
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

std::vector<FightState::Prey> FightState::takePrey() { return std::exchange(prey_, {}); }

int FightState::join(
	const Tables& tables,
	const std::vector<Joiner>& walkers,
	int first,
	const ShapeOf& shapeOf,
	bool attacked
) {
	if (world_.region() == nullptr || walkers.empty())
		return -1;
	provoked_ = provoked_ || attacked;
	const MonsterRow* villager = tables.monster("villager");
	if (villager == nullptr) {
		LOG_ERROR("fight", "monsters.tsv has no villager row: the villagers cannot fight");
		return -1;
	}
	int firstMonster = -1;
	std::map<std::string, int> ordinals;
	for (const Joiner& j : walkers) {
		MonsterRow& row = people_[j.npc->id];
		const MonsterRow* base = tables.monster(j.npc->fights); // a guard's own (plan village-guards)
		row = base != nullptr ? *base : *villager;
		row.id = "villager:" + j.npc->id;
		row.name = j.npc->name;
		row.model = j.npc->model;
		row.texture = j.npc->texture;
		row.size = j.npc->size;
		row.facingDeg = j.npc->facingDeg;
		row.clips = villager->clips; // the body stays a villager's (plan bandit-lair: one fights as a bandit)
		std::vector<std::string> errors;
		if (const ModelInfo* info = shapeOf(row, errors))
			shapes_[row.id] = info;
		for (const std::string& e : errors)
			LOG_ERROR("fight", e);
		Monster m;
		m.row = &row;
		m.key = std::string(VILLAGER_KEY) + (j.key.empty() ? lineKey(ordinals, j.npc->id, "") : j.key);
		m.x = m.homeX = j.x;
		m.y = j.y;
		m.z = m.homeZ = j.z;
		m.yawDeg = j.yawDeg;
		m.health = row.hp;
		const int i = monsters_.join(m);
		shown_.emplace_back();
		gone_.push_back(false);
		carried_.emplace_back();
		setUp(static_cast<size_t>(i));
		restore(static_cast<size_t>(i));
		if (j.walker == first)
			firstMonster = i;
	}
	return firstMonster;
}

bool FightState::addBounty(
	const Tables& tables,
	const std::string& id,
	const std::string& key,
	float x,
	float z,
	const ShapeOf& shapeOf
) {
	const MonsterRow* row = tables.monster(id);
	if (row == nullptr || world_.region() == nullptr)
		return false;
	std::vector<std::string> errors;
	shapes_[row->id] = shapeOf(*row, errors);
	for (const std::string& e : errors)
		LOG_ERROR("fight", e);
	const auto i = static_cast<size_t>(monsters_.add(world_, *row, key, x, z));
	shown_.emplace_back();
	gone_.push_back(false);
	carried_.emplace_back();
	setUp(i);
	restore(i);
	return true;
}

void FightState::removeBounty(const std::string& key) {
	for (size_t i = 0; i < monsters_.all.size(); i++)
		if (Monster& m = monsters_.all[i]; m.bounty && m.key == key) {
			monsters_.kill(static_cast<int>(i));
			shown_[i].info = nullptr; // no corpse shown, no kill stored
			gone_[i] = true;
		}
}

const Monster* FightState::bounty(const std::string& key) const {
	const auto it = std::ranges::find_if(monsters_.all, [&](const Monster& m) { return m.bounty && m.key == key; });
	return it == monsters_.all.end() ? nullptr : &*it;
}

bool FightState::provoked() const { return provoked_; }

float FightState::targetDistance(const FightParty& p) const {
	if (world_.empty())
		return std::numeric_limits<float>::infinity();
	const PartySpot party = spot(p);
	const int i = monsters_.nearestInView(world_, party, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	return i < 0 ? std::numeric_limits<float>::infinity() : monsters_.distanceTo(party, i);
}

void FightState::store(MapState& state) const {
	state.kills = kills_;
	state.wasting.clear();
	state.provoked = provoked_;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() && shown_[i].info != nullptr)
			state.kills[m.key] = {m.x, m.y, m.z, m.yawDeg, gone_[i], carried_[i].item, carried_[i].emptied};
		else if (m.alive() && hasCondition(m, MonsterCondition::Wasting))
			state.wasting[m.key] = {m.waste, m.timers[static_cast<size_t>(MonsterCondition::Wasting)]};
	}
}

void FightState::respawn(const Tables& tables, const std::vector<Obstacle>& decor) {
	kills_.clear();
	wasting_.clear();
	provoked_ = false;
	missiles_.clear();
	decor_ = decor;
	if (!world_.empty())
		place(tables, decor);
	say("The monsters are back");
}

void FightState::changeGround(const std::vector<Obstacle>& decor) {
	decor_ = decor;
	if (!world_.empty())
		monsters_.findWays(world_, decor);
}

bool FightState::sees(const FightParty& p, float x, float y, float z) const {
	const PartySpot party = spot(p);
	return world_.empty() || world_.clear(party.x, party.eye, party.z, x, y, z);
}

PartySpot FightState::spot(const FightParty& p) const {
	return {
		p.body->x,
		p.body->feet,
		p.body->z,
		p.body->eye(),
		partyBuff(*p.party, SpellEffect::Unseen) != nullptr // plan magic-master
	};
}

MonsterHour FightState::hour(const FightParty& p) const { return monsterHour(p.minutes, world_.openSky()); }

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
	monsters_.hour = hour(p);
	// Families already on the party before this update: they called when the first of them noticed it.
	std::set<std::string> called;
	for (const Monster& m : monsters_.all)
		if (onParty(m))
			called.insert(m.row->family);
	for (const MonsterEvent& e : monsters_.update(world_, ground, party, seconds, rng_))
		if (e.kind == MonsterEvent::Kind::Bite && bites && e.foe != THE_PARTY)
			maul(p, e.monster, e.foe);
		else if (e.kind == MonsterEvent::Kind::Bite && bites)
			bite(p, e.monster);
		else if (e.kind == MonsterEvent::Kind::Shot && bites)
			shoot(p, e.monster);
		else if (e.kind == MonsterEvent::Kind::Noticed) {
			const MonsterRow& row = *monsters_.all[static_cast<size_t>(e.monster)].row;
			if (!called.insert(row.family).second)
				continue;
			sound(FightEvent::Kind::Notice, e.monster);
			if (!row.shouts.empty()) // plan bandits-thieves
				say(std::format(
					"{}: \"{}\"",
					row.name,
					row.shouts[static_cast<size_t>(rng_.range(0, static_cast<int>(row.shouts.size()) - 1))]
				));
		} else if (e.kind == MonsterEvent::Kind::Wasted)
			died(p, e.monster);
	flyMissiles(p, seconds);
	cloakIn_ -= seconds; // plan magic-master; in turn mode burnNear once a round
	if (bites && cloakIn_ <= 0.f) {
		burnNear(p);
		cloakIn_ = CLOAK_SECONDS;
	}
}

void FightState::readyAll() { ready_ = {}; }

std::vector<int> FightState::strikers(const FightParty& p) {
	const PartySpot party = spot(p);
	std::vector<int> out;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		Monster& m = monsters_.all[i];
		if (!m.alive() || gone_[i] || std::exchange(m.skipsRound, false))
			continue;
		const Spot target = monsters_.targetOf(static_cast<int>(i), party);
		if (m.foe != THE_PARTY && !near(p, m)) // a fight far off holds up no round
			continue;
		if ((m.state == MonsterState::Attack && canAct(m)) || monsters_.mayShoot(world_, static_cast<int>(i), target))
			out.push_back(static_cast<int>(i));
	}
	return out;
}

void FightState::strike(const FightParty& p, int i) {
	if (i < 0 || static_cast<size_t>(i) >= monsters_.all.size() || !monsters_.all[static_cast<size_t>(i)].alive())
		return;
	Monster& m = monsters_.all[static_cast<size_t>(i)];
	if (!canAct(m)) // a stun landed after the round's strikers were named
		return;
	m.skipsRound = hasCondition(m, MonsterCondition::Slowed);
	if (monsters_.mayShoot(world_, i, monsters_.targetOf(i, spot(p))))
		shoot(p, i);
	else if (m.foe != THE_PARTY)
		maul(p, i, m.foe);
	else
		bite(p, i);
}

void FightState::flyMissiles(const FightParty& p, float seconds) {
	flyFlares(seconds);
	for (Missile& m : missiles_) {
		if (m.spell != nullptr && !m.from.monster()) { // plan magic-normal-spells
			if (!flySpell(p, m, seconds))
				m.left = 0.f;
			continue;
		}
		if (m.from.monster() && m.glows()) { // plan monster-spells
			if (!flyMonsterSpell(p, m, seconds))
				m.left = 0.f;
			continue;
		}
		if (m.free) { // plan free-shot
			if (!flyFree(p, m, seconds))
				m.left = 0.f;
			continue;
		}
		const float step = std::min(m.left, ARROW_SPEED * seconds);
		m.x += m.dx * step;
		m.y += m.dy * step;
		m.z += m.dz * step;
		m.left -= step;
		if (m.left <= 0.f && m.foe != THE_PARTY)
			landOnMonster(p, m);
		else if (m.left <= 0.f && m.target >= 0) {
			if (m.from.monster())
				landOnCharacter(p, m);
			else
				land(p, m);
			m.target = -1;
		}
	}
	std::erase_if(missiles_, [](const Missile& m) { return m.left <= 0.f; });
}

std::string FightState::breaks(const FightParty& p, Character& c, int percent) {
	const int broken = breakWorn(c, percent, rng_); // plan repair-skill
	if (broken < 0)
		return {};
	const std::string what = itemName(*p.tables, c.doll[static_cast<size_t>(broken)]);
	LOG_INFO("fight", std::format("{}'s {} breaks", c.name, what));
	return std::format("; {}'s {} breaks!", c.name, what);
}

void FightState::bite(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	const MonsterStrength now = strengthAt(*m.row, hour(p));
	Party& party = *p.party;
	const int victim = pickVictim(*p.partyTables, party, rng_);
	if (victim < 0)
		return;
	Character& c = party.members[static_cast<size_t>(victim)];
	sound(FightEvent::Kind::Bite, i);
	if (!rollHit(now.attack, armourClass(*p.tables, *p.partyTables, c).total(), rng_)) {
		say(std::format("{} misses {}", m.row->name, c.name));
		return;
	}
	const int damage = damageCharacter(*p.tables, c, DamageType::Physical, std::max(0, rollDice(now.damage, rng_)));
	const std::string ill =
		inflict(*p.tables, *p.partyTables, c, m.row->inflicts, p.minutes, rng_); // plan party-conditions
	say(std::format("{} {} {} for {}{}{}", m.row->name, m.row->verb, c.name, damage, ill, breaks(p, c, m.row->breaks)));
	LOG_INFO("fight", std::format("{} {} {} for {}: health {}", m.row->name, m.row->verb, c.name, damage, c.health));
	if (::partyDown(*p.partyTables, party))
		down_ = true;
}

void FightState::shoot(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	const MonsterStrength now = strengthAt(*m.row, hour(p));
	const bool atParty = m.foe == THE_PARTY;
	const int victim = atParty ? pickVictim(*p.partyTables, *p.party, rng_) : -1;
	if (atParty && victim < 0)
		return;
	Missile arrow;
	arrow.x = m.x;
	const ModelInfo* model = shown_[static_cast<size_t>(i)].info;
	// A caster can be wider than tall (a bat, an ooze): from the middle of its model, not of its size.
	arrow.y = m.y +
			  m.row->size *
				  (m.row->casts() && model != nullptr ? (model->idleTop - model->idleBottom) * SPELL_FROM : SHOULDER);
	arrow.z = m.z;
	const Spot at = monsters_.targetOf(i, spot(p));
	const float dx = at.x - arrow.x, dy = at.eye - (atParty ? ARROW_UNDER_EYE : 0.f) - arrow.y, dz = at.z - arrow.z;
	const float d = std::max(std::hypot(dx, dy, dz), 0.01f);
	arrow.dx = dx / d;
	arrow.dy = dy / d;
	arrow.dz = dz / d;
	arrow.left = d;
	arrow.from = {Caster::Kind::Monster, i};
	arrow.target = victim;
	arrow.foe = m.foe;
	arrow.type = m.row->shotType;
	// A spell always lands: armour class does not count, the resistance to its type does (plan monster-spells).
	const int armour = atParty ? armourClass(*p.tables, *p.partyTables, p.party->members[static_cast<size_t>(victim)])
									 .total()
							   : monsters_.all[static_cast<size_t>(m.foe)].row->armour;
	arrow.hits = m.row->casts() || rollHit(now.attack, armour, rng_);
	arrow.damage = std::max(0, rollDice(now.shot, rng_));
	if (atParty || near(p, m))
		sound(m.row->casts() ? FightEvent::Kind::Cast : FightEvent::Kind::Release, i);
	launch(arrow);
}

bool FightState::near(const FightParty& p, const Monster& m) const {
	return std::hypot(m.x - p.body->x, m.z - p.body->z) <= FIGHT_NEAR;
}

void FightState::maul(const FightParty& p, int i, int foe) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	const MonsterStrength now = strengthAt(*m.row, hour(p));
	const Monster& o = monsters_.all[static_cast<size_t>(foe)];
	if (!m.alive() || !o.alive()) // killed a moment ago, in the same update
		return;
	if (near(p, m))
		sound(FightEvent::Kind::Bite, i);
	if (!rollHit(now.attack, o.row->armour, rng_)) {
		monsters_.hit(world_, foe, 0, i);
		return;
	}
	wound(p, i, foe, DamageType::Physical, std::max(0, rollDice(now.damage, rng_)));
}

void FightState::landOnMonster(const FightParty& p, const Missile& shot) {
	if (!monsters_.all[static_cast<size_t>(shot.foe)].alive())
		return;
	if (shot.hits)
		wound(p, shot.from.index, shot.foe, shot.type, shot.damage);
	else
		monsters_.hit(world_, shot.foe, 0, shot.from.index);
}

void FightState::wound(const FightParty& p, int i, int foe, DamageType type, int damage) {
	const Monster& o = monsters_.all[static_cast<size_t>(foe)];
	const std::string& killer = monsters_.all[static_cast<size_t>(i)].row->name;
	if (!monsters_.hit(world_, foe, resistedDamage(*o.row, type, damage), i))
		return;
	// The last hit decides (the user, 2026-12-26): a monster's kill brings the party no experience, its corpse lies all
	// the same.
	carried_[static_cast<size_t>(foe)] = {rollLoot(*p.tables, *o.row, rng_), false};
	LOG_INFO("fight", std::format("{} kills {}", killer, o.row->name));
	if (!near(p, o))
		return;
	sound(FightEvent::Kind::Die, foe);
	if (sees(p, o.x, o.y + o.row->size * 0.5f, o.z))
		say(std::format("{} kills {}", killer, o.row->name));
}

void FightState::died(const FightParty& p, int i) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	sound(FightEvent::Kind::Die, i);
	if (m.row->animal && m.prey)
		prey_.push_back({m.x, m.z});
	carried_[static_cast<size_t>(i)] = {rollLoot(*p.tables, *m.row, rng_), false}; // plan monster-loot
	const std::array<int, PARTY_SIZE> got = giveKillExperience(*p.partyTables, *p.party, m.row->xp);
	const int most = *std::ranges::max_element(got); // the Learning bonus in it
	say(std::format("{} dies: {} experience each", m.row->name, most));
	LOG_INFO("fight", std::format("{} dies: {} experience each", m.row->name, most));
}

void FightState::land(const FightParty& p, const Missile& shot) {
	Monster& m = monsters_.all[static_cast<size_t>(shot.target)];
	const std::string& who = p.party->members[static_cast<size_t>(shot.from.index)].name;
	if (!m.alive())
		return;
	if (!shot.hits) {
		say(std::format("{} misses {}", who, m.row->name));
		monsters_.hit(world_, shot.target, 0);
		return;
	}
	sound(FightEvent::Kind::ArrowHit);
	strike(p, shot.target, who, "shoots", shot.damage, DamageType::Physical, shot.extra);
}

void FightState::landOnCharacter(const FightParty& p, const Missile& shot) {
	if (shot.target < 0 || shot.target >= PARTY_SIZE)
		return;
	const MonsterRow& row = *monsters_.all[static_cast<size_t>(shot.from.index)].row;
	Character& c = p.party->members[static_cast<size_t>(shot.target)];
	if (!shot.hits) {
		say(std::format("{} misses {}", row.name, c.name));
		return;
	}
	// A grandmaster's shield or Wind Wall first, against what is no spell (plans weapon-armour-ranks,
	// magic-expert-effects), then the resistance.
	const bool spell = shot.type != DamageType::Physical; // plan monster-spells
	const int past = spell ? shot.damage : resistedDamage(shot.damage, missileShare(*p.tables, c));
	const int resisted = std::clamp(characterResistance(*p.tables, c, shot.type), 0, IMMUNE);
	const int taken = damageCharacter(*p.tables, c, shot.type, past);
	// The shot's own condition and break, not the bite's.
	const std::string ill = inflict(*p.tables, *p.partyTables, c, row.shotInflicts, p.minutes, rng_);
	const std::string who = row.casts() ? row.name + "'s " + row.shotName : row.name;
	const std::string cut = spell && resisted > 0 ? std::format(" ({} % resisted)", resisted) : "";
	if (spell)
		sound(FightEvent::Kind::SpellHit);
	say(std::format("{} hits {} for {}{}{}{}", who, c.name, taken, cut, ill, breaks(p, c, row.shotBreaks)));
	LOG_INFO("fight", std::format("{} hits {} for {}: health {}", row.name, c.name, taken, c.health));
	if (::partyDown(*p.partyTables, *p.party))
		down_ = true;
}

void FightState::strike(
	const FightParty& p,
	int target,
	const std::string& who,
	const char* verb,
	int damage,
	DamageType type,
	const std::vector<DamagePart>& extra,
	const Affliction* affliction
) {
	Monster& m = monsters_.all[static_cast<size_t>(target)];
	const MonsterRow& row = *m.row;
	expose(p); // plan magic-master: a spark left lying, a cloak's burn too
	int taken = resistedDamage(row, type, damage);
	const int percent = row.resist[static_cast<size_t>(type)];
	std::string line;
	if (std::ranges::any_of(extra, [](const DamagePart& d) { return !d.drain; })) {
		auto part = [&](DamageType t, int amount) {
			const int cut = row.resist[static_cast<size_t>(t)];
			const char* name = DAMAGE_TYPE_NAMES[static_cast<size_t>(t)];
			if (immune(row, t))
				return std::format("0 {} (immune)", name);
			const int got = resistedDamage(row, t, amount);
			if (cut < 0)
				return std::format("{} {} (weak to it)", got, name);
			return cut > 0 ? std::format("{} {} ({} % resisted)", got, name, cut) : std::format("{} {}", got, name);
		};
		std::string parts = part(type, damage);
		for (const DamagePart& d : extra) {
			if (d.drain)
				continue;
			taken += resistedDamage(row, d.type, d.amount);
			parts += ", " + part(d.type, d.amount);
		}
		line = std::format("{} {} {} for {}: {}", who, verb, row.name, taken, parts);
	} else if (immune(row, type))
		line = std::format("{} is immune to {} damage", row.name, DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]);
	else if (percent > 0)
		line = std::format("{} {} {} for {} ({} % resisted)", who, verb, row.name, taken, percent);
	else if (percent < 0)
		line = std::format(
			"{} {} {} for {} (weak to {})",
			who,
			verb,
			row.name,
			taken,
			DAMAGE_TYPE_NAMES[static_cast<size_t>(type)]
		);
	else
		line = std::format("{} {} {} for {}", who, verb, row.name, taken);
	// The blow first: it ends a fright or a calm, what comes with it does not.
	const bool dead = monsters_.hit(world_, target, taken);
	if (!dead) {
		line += startDrain(m, extra);
		if (affliction != nullptr)
			line += afflict(m, *affliction);
	}
	say(std::move(line));
	if (dead)
		died(p, target);
}

std::string FightState::afflict(Monster& m, const Affliction& a) {
	const bool fresh = !hasCondition(m, a.condition);
	const int percent = m.row->resist[static_cast<size_t>(a.type)];
	const float seconds = a.seconds * static_cast<float>(std::max(0, IMMUNE - percent)) / static_cast<float>(IMMUNE);
	if (!m.suffer(a.condition, seconds, a.slow) || !fresh)
		return {};
	return std::format("; it is {}", MONSTER_CONDITION_IDS[static_cast<size_t>(a.condition)]);
}

std::optional<FightState::Affliction> FightState::weaponStun(const FightParty& p, const Character& c) {
	const Attack a = meleeAttack(*p.tables, *p.partyTables, c);
	if (a.stun <= 0 || rng_.below(100) >= a.stun)
		return std::nullopt;
	return a.holds ? Affliction{MonsterCondition::Held, HOLD_SECONDS}
				   : Affliction{MonsterCondition::Stunned, STUN_SECONDS};
}

std::string FightState::startDrain(Monster& m, const std::vector<DamagePart>& extra) {
	std::string said;
	for (const DamagePart& d : extra) {
		if (!d.drain)
			continue;
		if (immune(*m.row, d.type))
			said = "; it is immune to the wasting";
		else if (m.startWasting(std::max(1, resistedDamage(*m.row, d.type, d.amount))))
			said = "; it wastes away";
	}
	return said;
}

bool FightState::mayAct(const FightParty& p, int i) const {
	const auto m = static_cast<size_t>(i);
	return i >= 0 && i < PARTY_SIZE && ready_[m] <= 0.f && !p.done[m] &&
		   ableToFight(*p.partyTables, p.party->members[m]);
}

int FightState::actor(const FightParty& p, int selected) const {
	if (mayAct(p, selected))
		return selected;
	for (int i = 0; i < PARTY_SIZE; i++)
		if (mayAct(p, i))
			return i;
	return -1;
}

int FightState::attacker(const FightParty& p, int selected, const std::function<bool(const Character&)>& can) const {
	const int start = selected >= 0 && selected < PARTY_SIZE ? selected : 0;
	for (int k = 0; k < PARTY_SIZE; k++) {
		const int i = (start + k) % PARTY_SIZE;
		if (mayAct(p, i) && can(p.party->members[static_cast<size_t>(i)]))
			return i;
	}
	return -1;
}

bool FightState::attack(const FightParty& p, int& selected, int target, int now) {
	const PartyTables& pt = *p.partyTables;
	Party& party = *p.party;
	if (world_.empty())
		return false;
	const PartySpot party0 = spot(p);
	if (target < 0)
		target = monsters_.nearestInView(world_, party0, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
	if (target < 0 || !monsters_.all[static_cast<size_t>(target)].alive())
		return false;
	const MonsterRow& aimed = *monsters_.all[static_cast<size_t>(target)].row;
	const float distance = monsters_.distanceTo(party0, target);
	const int actor = attacker(p, selected, [&](const Character& member) {
		return chooseBlow(*p.tables, member, distance, aimed.reach) != Blow::None;
	});
	if (actor < 0) {
		if (const int up = this->actor(p, selected); up >= 0) {
			const Character& c = party.members[static_cast<size_t>(up)];
			const bool afraid = c.conditions.test(static_cast<size_t>(Condition::Afraid));
			say(std::format("{} {} the {}", c.name, afraid ? "is too afraid to strike" : "cannot reach", aimed.name));
		}
		return false;
	}
	const Character& c = party.members[static_cast<size_t>(actor)];
	const Blow blow = chooseBlow(*p.tables, c, distance, aimed.reach);
	if (fumbled(p, actor, blow, now))
		return true;
	if (blow == Blow::Melee && c.conditions.test(static_cast<size_t>(Condition::Insane)))
		target = anyInReach(p, target);
	spend(p, actor, blow, now);
	if (blow == Blow::Shot) {
		sound(FightEvent::Kind::Release);
		const int arrows = rangedAttack(*p.tables, pt, c).arrows; // plan weapon-armour-ranks
		for (int k = 0; k < arrows; k++)
			shootAt(p, actor, target, k);
		return true;
	}
	const Monster& m = monsters_.all[static_cast<size_t>(target)];
	sound(FightEvent::Kind::Swing);
	if (!rollHit(blowAttack(*p.tables, pt, c, blow), blowArmour(*p.tables, pt, c, blow, m.row->armour), rng_)) {
		say(std::format("{} misses {}", c.name, m.row->name));
		monsters_.hit(world_, target, 0);
		return true;
	}
	const int damage = rollBlowDamage(*p.tables, pt, c, blow, rng_);
	const std::vector<DamagePart> extra = rollEnchantmentDamage(*p.tables, c, blow, rng_);
	sound(FightEvent::Kind::Hit);
	const std::optional<Affliction> stun = weaponStun(p, c); // plan monster-conditions
	strike(p, target, c.name, "hits", damage, DamageType::Physical, extra, stun ? &*stun : nullptr);
	return true;
}

void FightState::shootAt(const FightParty& p, int actor, int target, int nth) {
	const Character& c = p.party->members[static_cast<size_t>(actor)];
	const Monster& m = monsters_.all[static_cast<size_t>(target)];
	const int armour = blowArmour(*p.tables, *p.partyTables, c, Blow::Shot, m.row->armour);
	Missile shot;
	shot.hits = rollHit(blowAttack(*p.tables, *p.partyTables, c, Blow::Shot), armour, rng_);
	if (shot.hits) {
		shot.damage = rollBlowDamage(*p.tables, *p.partyTables, c, Blow::Shot, rng_);
		shot.extra = rollEnchantmentDamage(*p.tables, c, Blow::Shot, rng_);
	}
	const PartySpot party = spot(p);
	const float aside = std::max(std::hypot(m.x - party.x, m.z - party.z), 0.01f);
	const float shift = SECOND_ARROW * static_cast<float>(nth) / aside;
	shot.x = party.x - (m.z - party.z) * shift;
	shot.y = party.eye - BOW_DROP;
	shot.z = party.z + (m.x - party.x) * shift;
	float tx = m.x - shot.x, ty = m.y + m.row->size * 0.3f - shot.y, tz = m.z - shot.z;
	const float d = std::sqrt(tx * tx + ty * ty + tz * tz);
	if (!shot.hits) { // it flies past
		tx += -tz * MISS_SPREAD * (rng_.chance(0.5f) ? 1.f : -1.f);
		ty += d * MISS_SPREAD * 0.5f;
	}
	const float len = std::sqrt(tx * tx + ty * ty + tz * tz);
	shot.dx = tx / len;
	shot.dy = ty / len;
	shot.dz = tz / len;
	shot.left = shot.hits ? d : std::min(d * 1.5f, CombatTuning::SHOT_RANGE);
	shot.target = target;
	shot.from = {Caster::Kind::Member, actor};
	launch(shot);
}

bool FightState::fumbled(const FightParty& p, int actor, Blow blow, int now) {
	const Character& c = p.party->members[static_cast<size_t>(actor)];
	if (!fumbles(*p.partyTables, c, rng_))
		return false;
	spend(p, actor, blow, now);
	sound(FightEvent::Kind::Swing);
	say(std::format("{} is cursed: the {} goes wrong", c.name, blow == Blow::Shot ? "shot" : "blow"));
	return true;
}

int FightState::anyInReach(const FightParty& p, int fallback) {
	const PartySpot party = spot(p);
	std::vector<int> near;
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		const auto k = static_cast<int>(i);
		if (m.alive() && !gone_[i] && m.state != MonsterState::Lie &&
			monsters_.distanceTo(party, k) <= std::max(CombatTuning::MELEE_REACH, m.row->reach) &&
			world_.clear(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z))
			near.push_back(k);
	}
	return near.empty() ? fallback : near[static_cast<size_t>(rng_.below(static_cast<int>(near.size())))];
}

void FightState::spend(const FightParty& p, int actor, Blow blow, int now) {
	const auto who = static_cast<size_t>(actor);
	recovery_[who] = ready_[who] = recoverySeconds(*p.tables, *p.partyTables, p.party->members[who], blow);
	acted_ = actor;
	actedAt_ = now;
	expose(p); // plan magic-master
}

// --- The free shot (plan free-shot) ---

bool FightState::shootFree(const FightParty& p, int selected, const ViewRay& ray, int now) {
	if (world_.empty())
		return false;
	const int actor = attacker(p, selected, [&](const Character& member) {
		return chooseBlow(*p.tables, member, CombatTuning::SHOT_RANGE, 0.f) == Blow::Shot;
	});
	if (actor < 0)
		return false;
	const Character& c = p.party->members[static_cast<size_t>(actor)];
	if (fumbled(p, actor, Blow::Shot, now))
		return true;
	spend(p, actor, Blow::Shot, now);
	sound(FightEvent::Kind::Release);
	const PartySpot party = spot(p);
	Missile shot;
	shot.x = party.x;
	shot.y = party.eye - BOW_DROP;
	shot.z = party.z;
	// To the ray's point at the end of the range: the arrow starts a little under the eye.
	const float tx = ray.x + ray.dx * CombatTuning::SHOT_RANGE - shot.x;
	const float ty = ray.y + ray.dy * CombatTuning::SHOT_RANGE - shot.y;
	const float tz = ray.z + ray.dz * CombatTuning::SHOT_RANGE - shot.z;
	const float d = std::sqrt(tx * tx + ty * ty + tz * tz);
	shot.dx = tx / d;
	shot.dy = ty / d;
	shot.dz = tz / d;
	shot.left = CombatTuning::SHOT_RANGE;
	shot.from = {Caster::Kind::Member, actor};
	const Attack bow = rangedAttack(*p.tables, *p.partyTables, c);
	shot.attack = bow.bonus();
	shot.pierce = bow.pierce;
	shot.hits = true;
	shot.free = true;
	shot.speed = ARROW_SPEED;
	const Missile first = shot;
	for (int k = 0; k < bow.arrows; k++) { // two by a master (plan weapon-armour-ranks), the first on the line
		const float turn = SECOND_ARROW_DEG * static_cast<float>(k) * std::numbers::pi_v<float> / 180.f;
		shot.dx = first.dx * std::cos(turn) - first.dz * std::sin(turn);
		shot.dz = first.dx * std::sin(turn) + first.dz * std::cos(turn);
		// The damage is rolled with the bow it leaves, whatever the hand holds when it lands.
		shot.damage = rollBlowDamage(*p.tables, *p.partyTables, c, Blow::Shot, rng_);
		shot.extra = rollEnchantmentDamage(*p.tables, c, Blow::Shot, rng_);
		launch(shot);
	}
	return true;
}

int FightState::monsterAt(float x, float y, float z) const {
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (m.alive() && !gone_[i] && y >= m.y - FREE_SLACK && y <= m.y + m.row->size + FREE_SLACK &&
			std::hypot(m.x - x, m.z - z) <= m.radius + FREE_SLACK)
			return static_cast<int>(i);
	}
	return -1;
}

bool FightState::hitFree(const FightParty& p, Missile& m, int i) {
	const MonsterRow& row = *monsters_.all[static_cast<size_t>(i)].row;
	const std::string& who = p.party->members[static_cast<size_t>(m.from.index)].name;
	if (!rollHit(m.attack, piercedArmour(row.armour, m.pierce), rng_)) {
		m.hits = false;
		say(std::format("{} misses {}", who, row.name));
		monsters_.hit(world_, i, 0);
		return false;
	}
	sound(FightEvent::Kind::ArrowHit);
	strike(p, i, who, "shoots", m.damage, m.type, m.extra);
	return true;
}

void FightState::stick(Missile& m) const {
	m.x -= m.dx * STUCK_BACK;
	m.y -= m.dy * STUCK_BACK;
	m.z -= m.dz * STUCK_BACK;
	m.resting = true;
	m.life = STUCK_SECONDS;
	m.left = 1.f; // gone at 0
}

bool FightState::flyFree(const FightParty& p, Missile& m, float seconds) {
	if (m.resting) {
		m.life -= seconds;
		return m.life > 0.f;
	}
	if (m.falling) {
		const float vx = m.dx * m.speed, vy = m.dy * m.speed - FREE_FALL * seconds, vz = m.dz * m.speed;
		m.speed = std::max(std::sqrt(vx * vx + vy * vy + vz * vz), 0.01f);
		m.dx = vx / m.speed;
		m.dy = vy / m.speed;
		m.dz = vz / m.speed;
	}
	// The way to the first decor box in it (a wall, a tree), exact: a fence is thinner than any step.
	float reach = std::min(m.left, m.speed * seconds);
	bool stopped = false;
	for (const Obstacle& o : decor_)
		if (const std::optional<float> t = o.blocks ? o.rayHit(m.x, m.y, m.z, m.dx, m.dy, m.dz) : std::nullopt;
			t && *t <= reach) {
			reach = *t;
			stopped = true;
		}
	const int steps = std::max(1, static_cast<int>(std::ceil(reach / FREE_STEP)));
	const float sub = reach / static_cast<float>(steps);
	for (int k = 0; k < steps; k++) {
		const float nx = m.x + m.dx * sub, ny = m.y + m.dy * sub, nz = m.z + m.dz * sub;
		if (!world_.openAt(nx, ny, nz)) {
			stopped = true;
			break;
		}
		m.x = nx;
		m.y = ny;
		m.z = nz;
		if (world_.underWater(ny))
			return false; // it sinks
		if (const int i = m.hits ? monsterAt(nx, ny, nz) : -1; i >= 0 && hitFree(p, m, i))
			return false;
	}
	if (stopped) {
		stick(m);
		return true;
	}
	m.left -= reach;
	if (m.left <= 0.f && !m.falling) {
		m.falling = true;
		m.left = FREE_FALL_MAX;
	}
	return m.left > 0.f;
}

int FightState::pick(const ViewRay& ray) const {
	int best = -1;
	float bestT = std::numeric_limits<float>::max();
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (gone_[i] || (!m.alive() && !m.corpse()))
			continue;
		// A sphere round its body: lower and flatter for a corpse or one that lies (plan bog-dead).
		const bool up = m.alive() && m.state != MonsterState::Lie;
		const float r = std::max(m.radius, m.row->size * (up ? 0.45f : 0.35f));
		const float cx = m.x - ray.x, cy = m.y + (up ? m.row->size * 0.4f : 0.2f) - ray.y, cz = m.z - ray.z;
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

bool FightState::cleared(const std::vector<std::string>& ids, const std::string& keys) const {
	bool any = false;
	for (const Monster& m : monsters_.all) {
		if (m.bounty || m.key.starts_with(VILLAGER_KEY) || !m.key.starts_with(keys) ||
			(!ids.empty() && !std::ranges::contains(ids, m.row->id)))
			continue;
		if (m.alive())
			return false;
		any = true;
	}
	return any;
}

bool FightState::isCorpse(int i) const { return monsters_.all[static_cast<size_t>(i)].corpse(); }

void FightState::loot(const FightParty& p, int i, int selected, const CellsOf& cells) {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	if (!m.corpse() || gone_[static_cast<size_t>(i)])
		return;
	if (monsters_.distanceTo(spot(p), i) > LOOT_REACH) {
		say(std::format("The {} is too far", m.row->name));
		return;
	}
	Party& party = *p.party;
	Carried& carried = carried_[static_cast<size_t>(i)];
	std::string text;
	if (!carried.emptied) {
		const int gold = std::max(0, rollDice(m.row->gold, rng_));
		const int cut = hirelingsCut(*p.partyTables, party, gold); // plan hirelings
		party.gold += gold - cut;
		carried.emptied = true;
		if (gold > 0)
			text = std::format("{} gold from the {}", gold, m.row->name);
		if (cut > 0)
			text += std::format(", {} of it to the hired help", cut);
		sound(FightEvent::Kind::Coins);
	}
	bool left = false;
	std::string error;
	if (const std::optional<Item> item = carried.item.empty() ? std::nullopt
															  : parseItem(*p.tables, carried.item, error)) {
		const int who = putInGrids(party, selected, *item, cells(*p.tables->item(item->id)));
		const std::string name = itemName(*p.tables, *item);
		left = who < 0;
		text += text.empty() ? "" : "; ";
		text += left ? std::format("no room for the {}", name)
					 : std::format("{} takes the {}", party.members[static_cast<size_t>(who)].name, name);
	}
	if (text.starts_with("no room"))
		text.front() = 'N';
	gone_[static_cast<size_t>(i)] = !left;
	say(text.empty() ? std::format("The {} had nothing", m.row->name) : text);
}

int FightState::nearestIndex(const PartySpot& party) const {
	int best = -1;
	float bestD = std::numeric_limits<float>::max();
	for (size_t i = 0; i < monsters_.all.size(); i++)
		if (monsters_.all[i].alive() && monsters_.distanceTo(party, static_cast<int>(i)) < bestD) {
			best = static_cast<int>(i);
			bestD = monsters_.distanceTo(party, best);
		}
	return best;
}

const Monster* FightState::nearest(const PartySpot& party) const {
	const int i = nearestIndex(party);
	return i < 0 ? nullptr : &monsters_.all[static_cast<size_t>(i)];
}

void FightState::killNearest(const FightParty& p) {
	const int best = nearestIndex(spot(p));
	if (best < 0)
		return;
	monsters_.kill(best);
	died(p, best);
}

void FightState::addObstacles(std::vector<Obstacle>& out) const {
	for (size_t i = 0; i < monsters_.all.size(); i++) {
		const Monster& m = monsters_.all[i];
		if (!m.alive() || m.state == MonsterState::Lie || shown_[i].info == nullptr)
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
			   return threatens(m) && std::hypot(m.x - x, m.z - z) <= distance;
		   });
}

int FightState::hostile() const {
	return static_cast<int>(std::ranges::count_if(monsters_.all, [](const Monster& m) {
		return onParty(m) || (m.state == MonsterState::Rise && m.foe == THE_PARTY);
	}));
}
