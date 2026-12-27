// The party's spells in a fight (plan magic-normal-spells, design.md Magic; out of fight_state.cpp, plan
// fight-damage-paths): a cast's checks and cost, the bolts, Sparks, Tremor and Turn Undead, the spells' missiles in
// flight; the spells on the party alone are castOnParty's (magic.h). tests/unit/fight_state_test.cpp.

#include "fight_state.h"
#include "afflictions.h"
#include "combat.h"
#include "damage.h"
#include "magic.h"
#include "rest.h"
#include "scrolls.h"
#include "../world/game_time.h"
#include "../core/logger.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <string>

namespace {

constexpr float SPELL_UNDER_EYE = 0.3f; // metres: where a monster's spell comes, under the view
constexpr float SPELL_STEP = 0.25f; // metres: a spell's missile tests its way in steps this long
constexpr float GRAVITY = 14.f; // metres a second a second, on a spark
constexpr float SPARK_RADIUS = 0.35f; // a spark hovers this high over the floor (its glow clear of the ground)
constexpr float SPARK_BOUNCE = 0.45f; // the share of its fall's speed a spark keeps up off the ground
constexpr float SPARK_GRIP = 0.65f; // the share of its speed ahead it keeps at a bounce
constexpr float SPARK_DRAG = 6.f; // metres a second a second it slows rolling on the ground
constexpr float SPARK_JITTER_DEG = 4.f; // a spark's throw strays this much off its place in the fan
constexpr float MARK_SLACK = 0.1f; // metres past a spell mark's box a missile hits it
constexpr float HIT_SLACK = 0.25f; // metres past a monster's radius a spell's missile hits it
constexpr float RAIN_SLANT_X = 0.3f, RAIN_SLANT_Z = 0.15f; // metres a rain's ball drifts for each it falls

// Whether the spell does something to monsters: one cast ends Unseen (plan magic-master).
bool atMonsters(SpellEffect effect) {
	switch (effect) {
	case SpellEffect::Bolt:
	case SpellEffect::Burst:
	case SpellEffect::Afflict:
	case SpellEffect::Sparks:
	case SpellEffect::Tremor:
	case SpellEffect::Ring:
	case SpellEffect::Cone:
	case SpellEffect::TurnUndead:
	case SpellEffect::Rain:
	case SpellEffect::Sight:
	case SpellEffect::Strike:
	case SpellEffect::AfflictAll:
		return true;
	default:
		return false;
	}
}

// What a school's blast does to a monster, for the message line.
const char* blastVerb(Skill school) {
	switch (school) {
	case Skill::Fire:
		return "burns";
	case Skill::Water:
		return "freezes";
	case Skill::Earth:
		return "batters";
	case Skill::Air:
		return "crushes";
	default:
		return "hits";
	}
}

} // namespace

bool FightState::blocked(float bx, float by, float bz) const {
	// The step's end alone (plan spells-through-walls): a SPELL_STEP is too short for MonsterGround::clear's samples.
	if (!world_.empty() && !world_.openAt(bx, by, bz))
		return true;
	return std::ranges::any_of(decor_, [&](const Obstacle& o) {
		return o.blocks && by >= o.y && by <= o.top() && o.contains(bx, bz);
	});
}

bool FightState::cast(
	const FightParty& p,
	int member,
	const SpellRow& spell,
	int monster,
	int character,
	int now,
	const ItemRow* scroll,
	int mark
) {
	if (member < 0 || member >= PARTY_SIZE)
		return false;
	const auto who = static_cast<size_t>(member);
	Character& c = p.party->members[who];
	const bool recovering = ready_[who] > 0.f;
	const CastCheck check = scroll != nullptr ? canCastScroll(*p.partyTables, c, *scroll, recovering)
											  : canCast(*p.partyTables, c, spell, recovering);
	if (check != CastCheck::Ok) {
		say(scroll != nullptr ? scrollRefusal(*p.partyTables, c, *scroll, spell, check) : castRefusal(c, spell, check));
		return false;
	}
	if (std::string why = placeRefusal(p, spell); !why.empty()) { // plan magic-master
		say(std::move(why));
		return false;
	}
	const SkillLevel known = scroll != nullptr ? scrollSkill(*scroll) : schoolSkill(c, spell.school);
	const PartySpot party = spot(p);
	if (spell.target == SpellTarget::Monster) {
		const bool flies = spell.effect != SpellEffect::Rain && spell.effect != SpellEffect::Strike;
		if (!flies)
			mark = -1; // only what flies strikes a spell mark
		if (monster < 0 && mark < 0 && !world_.empty()) {
			monster = monsters_.nearestInView(world_, party, p.yawDeg, VIEW_HALF_DEG, CombatTuning::SHOT_RANGE);
			if (monster < 0 && flies)
				mark = markInView(p, &spell, CombatTuning::SHOT_RANGE);
		}
		if (mark < 0 && (monster < 0 || !monsters_.all[static_cast<size_t>(monster)].alive())) {
			say(std::format("{}: no monster in view", spell.name));
			return false;
		}
		if (std::string why = strikeRefusal(party, spell, known.rank, monster); !why.empty()) {
			say(std::move(why));
			return false;
		}
	}
	if (spell.target == SpellTarget::Character && !wholeParty(spell, known.rank) &&
		(character < 0 || character >= PARTY_SIZE)) {
		say(std::format("{}: on whom?", spell.name));
		return false;
	}
	const int on = wholeParty(spell, known.rank) ? -1 : character;
	if (std::string why = targetRefusal(*p.tables, *p.party, spell, on, known, p.minutes);
		!why.empty()) { // plan magic-expert-effects
		say(std::move(why));
		return false;
	}
	if (scroll != nullptr)
		useUp(c, scroll->id);
	else
		c.mana -= spell.mana;
	recovery_[who] = ready_[who] = spellRecovery(*p.tables, *p.partyTables, c, spell, known.rank);
	acted_ = member;
	actedAt_ = now;
	sound(FightEvent::Kind::Cast);
	LOG_INFO(
		"fight",
		std::format(
			"{} casts {}{} (mana {} left)",
			c.name,
			spell.name,
			scroll != nullptr ? " from a scroll" : "",
			c.mana
		)
	);
	if (fumbles(*p.partyTables, c, rng_)) { // plan party-conditions: the mana (or the scroll) is gone
		say(std::format("{} is cursed: {} fails", c.name, spell.name));
		return true;
	}
	if (atMonsters(spell.effect))
		expose(p);
	switch (spell.effect) {
	case SpellEffect::Bolt:
	case SpellEffect::Burst:
	case SpellEffect::Afflict:
		castBolt(p, member, spell, known, monster, mark);
		break;
	case SpellEffect::Sparks:
		castSparks(p, member, spell, known);
		break;
	case SpellEffect::Tremor:
		castTremor(p, member, spell, known);
		break;
	case SpellEffect::Ring:
		castRing(p, member, spell, known);
		break;
	case SpellEffect::Cone:
		castCone(p, member, spell, known);
		break;
	case SpellEffect::TurnUndead:
		castTurnUndead(p, member, spell, known);
		break;
	case SpellEffect::Rain:
		castRain(p, member, spell, known, monster);
		break;
	case SpellEffect::Sight:
		castSight(p, member, spell, known);
		break;
	case SpellEffect::Strike:
		castStrike(p, member, spell, known, monster);
		break;
	case SpellEffect::AfflictAll:
		castAfflictAll(p, member, spell, known);
		break;
	case SpellEffect::WayHome: // the game asked where to, and makes the trip (takeHomeward)
		homeward_ = true;
		say(std::format("{} casts {}", c.name, spell.name));
		break;
	default:
		say(castOnParty(*p.tables, *p.partyTables, *p.party, member, character, spell, p.minutes, rng_, known).text);
		break;
	}
	return true;
}

bool FightState::seesMark(const PartySpot& party, int mark) const {
	const SpellMarks::Mark& m = world_.marks()->all()[static_cast<size_t>(mark)];
	return world_.openLine(party.x, party.eye, party.z, m.x, m.y, m.z);
}

int FightState::pickMark(const FightParty& p, const ViewRay& ray) const {
	if (world_.marks() == nullptr)
		return -1;
	const int i = world_.marks()->pick(ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz, CombatTuning::SHOT_RANGE);
	return i >= 0 && seesMark(spot(p), i) ? i : -1;
}

int FightState::markInView(const FightParty& p, const SpellRow* spell, float range) const {
	if (world_.marks() == nullptr)
		return -1;
	const PartySpot party = spot(p);
	const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float cosHalf = std::cos(VIEW_HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float nearest = range;
	for (size_t i = 0; i < world_.marks()->all().size(); i++) {
		const SpellMarks::Mark& m = world_.marks()->all()[i];
		const float dx = m.x - party.x, dz = m.z - party.z, d = std::hypot(dx, dz);
		if (m.struck || (spell != nullptr && m.line->spell != spell->id) || d >= nearest ||
			-std::sin(yaw) * dx - std::cos(yaw) * dz < cosHalf * d || !seesMark(party, static_cast<int>(i)))
			continue;
		nearest = d;
		best = static_cast<int>(i);
	}
	return best;
}

bool FightState::hitMark(const FightParty& p, const Missile& m, float x, float y, float z) {
	SpellMarks* marks = world_.marks();
	const int i = marks != nullptr ? marks->at(x, y, z, MARK_SLACK) : -1;
	if (i < 0)
		return false;
	const IndoorMark& line = *marks->all()[static_cast<size_t>(i)].line;
	if (line.spell != m.spell->id) {
		say(std::format(
			"{}'s {} changes nothing here",
			p.party->members[static_cast<size_t>(m.from.index)].name,
			m.spell->name
		));
		return true;
	}
	marks->strike(static_cast<size_t>(i));
	sound(FightEvent::Kind::SpellHit);
	if (!line.says.empty())
		say(line.says);
	return true;
}

void FightState::castBolt(
	const FightParty& p,
	int member,
	const SpellRow& spell,
	SkillLevel known,
	int monster,
	int mark
) {
	const PartySpot party = spot(p);
	Missile bolt;
	bolt.x = party.x;
	bolt.y = party.eye - 0.2f;
	bolt.z = party.z;
	float tx = 0.f, ty = 0.f, tz = 0.f;
	if (mark >= 0) {
		const SpellMarks::Mark& m = world_.marks()->all()[static_cast<size_t>(mark)];
		tx = m.x - bolt.x;
		ty = m.y - bolt.y;
		tz = m.z - bolt.z;
	} else {
		const Monster& m = monsters_.all[static_cast<size_t>(monster)];
		tx = m.x - bolt.x;
		ty = m.y + m.row->size * 0.4f - bolt.y;
		tz = m.z - bolt.z;
	}
	const float d = std::max(std::sqrt(tx * tx + ty * ty + tz * tz), 0.01f);
	bolt.dx = tx / d;
	bolt.dy = ty / d;
	bolt.dz = tz / d;
	bolt.left = CombatTuning::SHOT_RANGE * 1.5f;
	bolt.target = mark >= 0 ? -1 : monster;
	bolt.mark = mark;
	bolt.from = {Caster::Kind::Member, member};
	const Character& caster = p.party->members[static_cast<size_t>(member)];
	bolt.damage = dealtDamage(caster, rollAmount(spell, known, 0, rng_));
	bolt.type = schoolDamage(spell.school);
	bolt.hits = true;
	bolt.spell = &spell;
	bolt.known = known;
	launch(bolt);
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
		spark.from = {Caster::Kind::Member, member};
		spark.damage = dealtDamage(p.party->members[static_cast<size_t>(member)], rollAmount(spell, known, 0, rng_));
		spark.type = schoolDamage(spell.school);
		spark.hits = true;
		spark.spell = &spell;
		spark.life = SPARK_LIFE;
		launch(spark);
	}
}

int FightState::strikeEach(
	const FightParty& p,
	int member,
	const SpellRow& spell,
	SkillLevel known,
	const char* verb,
	const std::function<bool(int)>& reaches
) {
	const Character& caster = p.party->members[static_cast<size_t>(member)];
	const std::string who = caster.name + "'s " + spell.name;
	const std::optional<Affliction> brings = afflictionOf(spell, known);
	int struck = 0;
	for (size_t at = 0; at < monsters_.all.size(); at++) {
		const auto i = static_cast<int>(at);
		if (!monsters_.all[at].alive() || !reaches(i))
			continue;
		struck++;
		sound(FightEvent::Kind::SpellHit);
		const int damage = dealtDamage(caster, rollAmount(spell, known, 0, rng_));
		strike(p, i, who, verb, damage, schoolDamage(spell.school), {}, brings ? &*brings : nullptr);
	}
	return struck;
}

std::optional<FightState::Affliction> FightState::afflictionOf(const SpellRow& spell, SkillLevel known) {
	if (!spell.afflicts)
		return std::nullopt;
	Affliction a;
	a.condition = *spell.afflicts;
	a.seconds = static_cast<float>(lengthMinutes(spell, known)) / GAME_MINUTES_PER_REAL_SECOND;
	a.slow = slowDivisor(spell, known.rank);
	a.type = schoolDamage(spell.school);
	return a;
}

void FightState::landAffliction(int target, const std::string& who, const Affliction& a) {
	Monster& m = monsters_.all[static_cast<size_t>(target)];
	const char* what = MONSTER_CONDITION_IDS[static_cast<size_t>(a.condition)];
	if (a.condition != MonsterCondition::Calmed)
		monsters_.hit(world_, target, 0);
	const bool had = hasCondition(m, a.condition);
	const bool hardened = m.hardened[static_cast<size_t>(a.condition)].times > 0;
	const std::string took = afflict(m, a);
	if (!took.empty())
		say(std::format("{}: {} is {}", who, m.row->name, what));
	else if (had)
		say(std::format("{}: {} is {} already", who, m.row->name, what));
	else if (immune(*m.row, a.type))
		say(std::format("{} is immune to {} magic", m.row->name, DAMAGE_TYPE_NAMES[static_cast<size_t>(a.type)]));
	else if (hardened)
		say(std::format("{}: {} shakes it off", who, m.row->name));
	else
		say(std::format("{}: {} is not {}", who, m.row->name, what));
	LOG_INFO(
		"fight",
		std::format("{}: {} {} for {:.1f} s", who, m.row->name, what, m.timers[static_cast<size_t>(a.condition)])
	);
}

void FightState::castTremor(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const float radius = spell.size[static_cast<size_t>(known.rank)].value_or(4.f);
	const int shaken = strikeEach(p, member, spell, known, "shakes", [&](int i) { // the flyers feel nothing
		return !monsters_.all[static_cast<size_t>(i)].aloft && monsters_.distanceTo(party, i) <= radius;
	});
	if (shaken == 0)
		say(std::format(
			"{}'s {}: no monster on the ground within {:.0f} m",
			p.party->members[static_cast<size_t>(member)].name,
			spell.name,
			radius
		));
}

void FightState::castRing(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const float radius = spell.size[static_cast<size_t>(known.rank)].value_or(6.f);
	flare(party.x, p.body->feet + 0.7f, party.z, p.yawDeg, 360.f, radius, 0.5f, 40, spell.school);
	const int burnt = strikeEach(p, member, spell, known, "burns", [&](int i) {
		return monsters_.distanceTo(party, i) <= radius;
	});
	if (burnt == 0)
		say(std::format(
			"{}'s {}: no monster within {:.0f} m",
			p.party->members[static_cast<size_t>(member)].name,
			spell.name,
			radius
		));
}

void FightState::castCone(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const PartySpot party = spot(p);
	const float reach = spell.size[static_cast<size_t>(known.rank)].value_or(8.f);
	const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float cosHalf = std::cos(CONE_HALF_DEG * std::numbers::pi_v<float> / 180.f);
	flare(party.x, party.eye - 0.4f, party.z, p.yawDeg, 2.f * CONE_HALF_DEG, reach, 0.4f, 19, spell.school);
	const int chilled = strikeEach(p, member, spell, known, "freezes", [&](int i) {
		const Monster& m = monsters_.all[static_cast<size_t>(i)];
		const float dx = m.x - party.x, dz = m.z - party.z, d = std::hypot(dx, dz);
		return monsters_.distanceTo(party, i) <= reach && -std::sin(yaw) * dx - std::cos(yaw) * dz >= cosHalf * d &&
			   wayOpen(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z);
	});
	if (chilled == 0)
		say(std::format(
			"{}'s {}: no monster in sight within {:.0f} m",
			p.party->members[static_cast<size_t>(member)].name,
			spell.name,
			reach
		));
}

bool FightState::wayOpen(float ax, float ay, float az, float bx, float by, float bz) const {
	if (!world_.clear(ax, ay, az, bx, by, bz))
		return false;
	const int steps = std::max(1, static_cast<int>(std::ceil(std::hypot(bx - ax, by - ay, bz - az) / SPELL_STEP)));
	for (int k = 1; k < steps; k++) { // the walls, and the decor's boxes `clear` does not know (a tree, a pillar)
		const float t = static_cast<float>(k) / static_cast<float>(steps);
		if (blocked(ax + (bx - ax) * t, ay + (by - ay) * t, az + (bz - az) * t))
			return false;
	}
	return true;
}

float FightState::burstRadius(const Missile& m) {
	return m.spell->effect == SpellEffect::Rain ? RAIN_BLAST
												: m.spell->size[static_cast<size_t>(m.known.rank)].value_or(3.f);
}

void FightState::burst(const FightParty& p, const Missile& m, int struck, float radius) {
	flare(m.x, m.y, m.z, 0.f, 360.f, radius, 0.3f, 12, m.spell->school);
	strikeEach(p, m.from.index, *m.spell, m.known, blastVerb(m.spell->school), [&](int i) {
		const Monster& o = monsters_.all[static_cast<size_t>(i)];
		if (i == struck)
			return true;
		const float middle = o.y + o.row->size * 0.5f;
		return std::hypot(o.x - m.x, middle - m.y, o.z - m.z) - o.radius <= radius &&
			   wayOpen(m.x, m.y, m.z, o.x, middle, o.z);
	});
}

void FightState::
	flare(float x, float y, float z, float yawDeg, float arcDeg, float reach, float seconds, int count, Skill school) {
	const bool round = arcDeg >= 360.f;
	for (int i = 0; i < count; i++) {
		const float share = static_cast<float>(i) / static_cast<float>(round ? count : count - 1) - 0.5f;
		const float a = (yawDeg + share * arcDeg) * std::numbers::pi_v<float> / 180.f;
		flares_.push_back(
			{x, y, z, -std::sin(a) * reach / seconds, 0.f, -std::cos(a) * reach / seconds, seconds, school}
		);
	}
}

void FightState::flyFlares(float seconds) {
	for (Flare& f : flares_) {
		f.x += f.dx * seconds;
		f.y += f.dy * seconds;
		f.z += f.dz * seconds;
		f.left -= seconds;
		if (world_.region() != nullptr) // over a rise, not into it
			f.y = std::max(f.y, world_.region()->heightAt(f.x, f.z) + 0.4f);
		else if (blocked(f.x, f.y, f.z))
			f.left = 0.f;
	}
	std::erase_if(flares_, [](const Flare& f) { return f.left <= 0.f; });
}

// --- Plan magic-master ---

std::string FightState::placeRefusal(const FightParty& p, const SpellRow& spell) const {
	switch (spell.effect) {
	case SpellEffect::Rain:
		return world_.indoor() != nullptr ? spell.name + " needs the open sky" : "";
	case SpellEffect::Sight:
		return world_.indoor() == nullptr ? spell.name + " needs walls and a roof round it" : "";
	case SpellEffect::Unseen:
		return hostile() > 0 ? spell.name + ": they have seen the party" : "";
	case SpellEffect::WayHome:
		return enemyNear(p.body->x, p.body->z, SAFE_DISTANCE) ? spell.name + ": there are enemies nearby" : "";
	default:
		return {};
	}
}

void FightState::expose(const FightParty& p) {
	if (std::erase_if(p.party->buffs, [](const Buff& b) { return b.effect == SpellEffect::Unseen; }) > 0)
		say("The party gives itself away");
}

bool FightState::inSight(const FightParty& p, int i, float range) const {
	const Monster& m = monsters_.all[static_cast<size_t>(i)];
	const PartySpot party = spot(p);
	if (!m.alive() || m.state == MonsterState::Lie || monsters_.distanceTo(party, i) > range)
		return false; // one still in the mud (plan bog-dead): nothing to see
	const float yaw = p.yawDeg * std::numbers::pi_v<float> / 180.f;
	const float cosHalf = std::cos(TURN_HALF_DEG * std::numbers::pi_v<float> / 180.f);
	const float dx = m.x - party.x, dz = m.z - party.z, d = std::max(std::hypot(dx, dz), 0.01f);
	return -std::sin(yaw) * dx - std::cos(yaw) * dz >= cosHalf * d &&
		   world_.clear(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z);
}

void FightState::castRain(const FightParty& p, int member, const SpellRow& spell, SkillLevel known, int monster) {
	const Monster& target = monsters_.all[static_cast<size_t>(monster)];
	const int balls = static_cast<int>(spell.size[static_cast<size_t>(known.rank)].value_or(12.f));
	const auto unit = [&] { return static_cast<float>(rng_.below(1001)) / 1000.f; }; // 0 to 1
	const float length = std::hypot(RAIN_SLANT_X, 1.f, RAIN_SLANT_Z);
	for (int i = 0; i < balls; i++) {
		const float a = unit() * 2.f * std::numbers::pi_v<float>, r = unit() * RAIN_SPREAD;
		const float x = target.x + r * std::cos(a), z = target.z + r * std::sin(a);
		Missile ball;
		ball.x = x - RAIN_SLANT_X * RAIN_HEIGHT;
		ball.y = world_.floorAt(x, target.y, z) + RAIN_HEIGHT;
		ball.z = z - RAIN_SLANT_Z * RAIN_HEIGHT;
		ball.dx = RAIN_SLANT_X / length;
		ball.dy = -1.f / length;
		ball.dz = RAIN_SLANT_Z / length;
		ball.left = RAIN_HEIGHT * 2.f;
		ball.from = {Caster::Kind::Member, member};
		ball.type = schoolDamage(spell.school);
		ball.hits = true;
		ball.spell = &spell;
		ball.known = known;
		ball.wait = RAIN_SECONDS * static_cast<float>(i) / static_cast<float>(balls);
		launch(ball);
	}
	say(std::format(
		"{} casts {} on {}",
		p.party->members[static_cast<size_t>(member)].name,
		spell.name,
		target.row->name
	));
}

void FightState::castSight(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const float reach = spell.size[static_cast<size_t>(known.rank)].value_or(CombatTuning::SHOT_RANGE);
	const int struck = strikeEach(p, member, spell, known, blastVerb(spell.school), [&](int i) {
		if (!inSight(p, i, reach))
			return false;
		const Monster& m = monsters_.all[static_cast<size_t>(i)];
		flare(m.x, m.y + 0.4f, m.z, 0.f, 360.f, m.radius + 1.f, 0.4f, 8, spell.school);
		return true;
	});
	if (struck == 0)
		say(std::format(
			"{}'s {}: no monster in sight within {:.0f} m",
			p.party->members[static_cast<size_t>(member)].name,
			spell.name,
			reach
		));
}

std::string FightState::strikeRefusal(const PartySpot& party, const SpellRow& spell, Rank rank, int monster) const {
	if (spell.effect != SpellEffect::Strike)
		return {};
	const Monster& m = monsters_.all[static_cast<size_t>(monster)];
	const float reach = spell.size[static_cast<size_t>(rank)].value_or(CombatTuning::SHOT_RANGE);
	if (monsters_.distanceTo(party, monster) > reach)
		return std::format("{}: {} is too far, it reaches {:.0f} m", spell.name, m.row->name, reach);
	if (!world_.clear(party.x, party.eye, party.z, m.x, m.y + m.row->size * 0.5f, m.z))
		return std::format("{}: {} is out of sight", spell.name, m.row->name);
	return {};
}

void FightState::castStrike(const FightParty& p, int member, const SpellRow& spell, SkillLevel known, int monster) {
	const Monster& m = monsters_.all[static_cast<size_t>(monster)];
	flare(m.x, m.y + m.row->size * 0.6f, m.z, 0.f, 360.f, m.radius + 1.f, 0.3f, 12, spell.school);
	strikeEach(p, member, spell, known, blastVerb(spell.school), [&](int i) { return i == monster; });
}

void FightState::castAfflictAll(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const float reach = spell.size[static_cast<size_t>(known.rank)].value_or(CombatTuning::SHOT_RANGE);
	const std::string who = p.party->members[static_cast<size_t>(member)].name + "'s " + spell.name;
	const std::optional<Affliction> brings = afflictionOf(spell, known);
	int seen = 0, took = 0;
	for (size_t at = 0; brings && at < monsters_.all.size(); at++) { // no beast or guard that means no harm
		const auto i = static_cast<int>(at);
		Monster& m = monsters_.all[at];
		if (!threatens(m) || !inSight(p, i, reach))
			continue;
		seen++;
		monsters_.hit(world_, i, 0);
		if (!afflict(m, *brings).empty()) {
			took++;
			flare(m.x, m.y + m.row->size * 0.6f, m.z, 0.f, 360.f, m.radius + 0.7f, 0.4f, 6, spell.school);
		}
	}
	if (seen == 0)
		say(std::format("{}: no enemy in sight within {:.0f} m", who, reach));
	else
		say(std::format(
			"{}: {} of {} {}",
			who,
			took,
			seen,
			brings ? MONSTER_CONDITION_IDS[static_cast<size_t>(brings->condition)] : ""
		));
}

void FightState::burnNear(const FightParty& p) {
	const Buff* cloak = partyBuff(*p.party, SpellEffect::Cloak);
	const SpellRow* spell = cloak != nullptr ? p.tables->spell(cloak->spell) : nullptr;
	if (spell == nullptr || world_.empty())
		return;
	const int damage = cloak->amount; // the first burn's message may end another buff: none of the cloak read later
	const float radius = spell->size[static_cast<size_t>(cloak->rank)].value_or(3.f);
	const PartySpot party = spot(p);
	bool burnt = false;
	for (size_t at = 0; at < monsters_.all.size(); at++) { // no beast or villager that means no harm, no calmed one
		const Monster& m = monsters_.all[at];
		if (!threatens(m) || calmed(m) || m.state == MonsterState::Lie ||
			monsters_.distanceTo(party, static_cast<int>(at)) > radius)
			continue;
		strike(p, static_cast<int>(at), spell->name, blastVerb(spell->school), damage, schoolDamage(spell->school));
		burnt = true;
	}
	if (!burnt)
		return;
	sound(FightEvent::Kind::SpellHit);
	flare(party.x, p.body->feet + 0.7f, party.z, p.yawDeg, 360.f, radius, 0.4f, 24, spell->school);
}

void FightState::castTurnUndead(const FightParty& p, int member, const SpellRow& spell, SkillLevel known) {
	const Character& caster = p.party->members[static_cast<size_t>(member)];
	const std::string who = caster.name + "'s " + spell.name;
	const float seconds = static_cast<float>(lengthMinutes(spell, known)) / GAME_MINUTES_PER_REAL_SECOND;
	int turned = 0;
	for (size_t at = 0; at < monsters_.all.size(); at++) {
		const auto i = static_cast<int>(at);
		const Monster& m = monsters_.all[at];
		if (!m.row->undead || !inSight(p, i, CombatTuning::SHOT_RANGE))
			continue;
		if (known.rank == Rank::Normal && m.health < m.row->hp)
			continue; // normal: only those the party has not hurt yet
		if (spell.amount[static_cast<size_t>(known.rank)].set) { // master up: it burns them first
			sound(FightEvent::Kind::SpellHit);
			const int damage = dealtDamage(caster, rollAmount(spell, known, 0, rng_));
			strike(p, i, who, "burns", damage, schoolDamage(spell.school));
			if (!m.alive())
				continue;
		}
		Monster& mm = monsters_.all[at];
		mm.setCondition(MonsterCondition::Turned, seconds); // the spell's own damage does not end it: set after
		if (mm.state != MonsterState::Rise) // one getting up flees once it stands (plan bog-dead)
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
	const bool rains = spell.effect == SpellEffect::Rain; // plan magic-master
	if (m.wait > 0.f) {
		m.wait -= seconds;
		return true;
	}
	const std::string who = p.party->members[static_cast<size_t>(m.from.index)].name + "'s " + spell.name;
	const float step = std::min(m.left, SPELL_SPEED * seconds);
	const int steps = std::max(1, static_cast<int>(std::ceil(step / SPELL_STEP)));
	const float sub = step / static_cast<float>(steps);
	for (int k = 0; k < steps; k++) { // a bolt never misses: it steers to its target as it moves
		const Monster* t = m.target >= 0 ? &monsters_.all[static_cast<size_t>(m.target)] : nullptr;
		if (t != nullptr) { // at a spell mark it flies straight
			if (!t->alive())
				return false; // it died before: the bolt fades
			const float tx = t->x - m.x, ty = t->y + t->row->size * 0.4f - m.y, tz = t->z - m.z;
			const float d = std::max(std::sqrt(tx * tx + ty * ty + tz * tz), 0.01f);
			m.dx = tx / d;
			m.dy = ty / d;
			m.dz = tz / d;
		}
		const float nx = m.x + m.dx * sub, ny = m.y + m.dy * sub, nz = m.z + m.dz * sub;
		if (hitMark(p, m, nx, ny, nz))
			return false;
		if (blocked(nx, ny, nz)) {
			if (spell.effect == SpellEffect::Burst || rains) // plan magic-expert-effects: it goes off there
				burst(p, m, -1, burstRadius(m));
			else
				say(who + " is stopped by something in the way");
			return false;
		}
		m.x = nx;
		m.y = ny;
		m.z = nz;
		m.left -= sub;
		if (const int under = rains ? monsterAt(m.x, m.y, m.z) : -1; under >= 0) {
			burst(p, m, under, burstRadius(m));
			return false;
		}
		if (t != nullptr && std::hypot(t->x - m.x, t->z - m.z) <= t->radius + HIT_SLACK && m.y >= t->y - HIT_SLACK &&
			m.y <= t->y + t->row->size + HIT_SLACK) {
			if (spell.effect == SpellEffect::Burst) {
				burst(p, m, m.target, burstRadius(m));
				return false;
			}
			sound(FightEvent::Kind::SpellHit);
			const std::optional<Affliction> brings = afflictionOf(spell, m.known); // plan monster-conditions
			if (brings && spell.effect == SpellEffect::Afflict)
				landAffliction(m.target, who, *brings);
			else
				strike(p, m.target, who, "hits", m.damage, m.type, {}, brings ? &*brings : nullptr);
			return false;
		}
		if (m.left <= 0.f)
			return false;
	}
	return true;
}

bool FightState::flyMonsterSpell(const FightParty& p, Missile& m, float seconds) {
	const bool atParty = m.foe == THE_PARTY; // else at a monster, where it is now (plan monsters-fight-monsters)
	Spot at = spot(p);
	at.eye -= SPELL_UNDER_EYE;
	if (!atParty) {
		const Monster& foe = monsters_.all[static_cast<size_t>(m.foe)];
		at = {.x = foe.x, .feet = foe.y, .z = foe.z, .eye = foe.y + foe.row->size * 0.5f};
	}
	const float step = SPELL_SPEED * seconds;
	const int steps = std::max(1, static_cast<int>(std::ceil(step / SPELL_STEP)));
	const float sub = step / static_cast<float>(steps);
	for (int k = 0; k < steps; k++) {
		const float tx = at.x - m.x, ty = at.eye - m.y, tz = at.z - m.z;
		const float d = std::hypot(tx, ty, tz);
		if (d <= std::max(sub, SPELL_STEP)) {
			if (atParty)
				landOnCharacter(p, m);
			else
				landOnMonster(p, m);
			return false;
		}
		m.dx = tx / d;
		m.dy = ty / d;
		m.dz = tz / d;
		const float nx = m.x + m.dx * sub, ny = m.y + m.dy * sub, nz = m.z + m.dz * sub;
		if (blocked(nx, ny, nz)) {
			const MonsterRow& row = *monsters_.all[static_cast<size_t>(m.from.index)].row;
			if (atParty)
				say(std::format("Something stops {}'s {}", row.name, row.shotName));
			return false;
		}
		m.x = nx;
		m.y = ny;
		m.z = nz;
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
			const std::string who = p.party->members[static_cast<size_t>(m.from.index)].name + "'s " + spell.name;
			strike(p, static_cast<int>(i), who, "hits", m.damage, m.type);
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
		if (hitMark(p, m, nx, ny, nz))
			return false;
		if (blocked(nx, ny, nz)) { // off a wall: back along the axis that was blocked
			if (!blocked(m.x - m.dx * dt, m.y, m.z + m.dz * dt))
				m.dx = -m.dx * SPARK_GRIP;
			else if (!blocked(m.x + m.dx * dt, m.y, m.z - m.dz * dt))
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
