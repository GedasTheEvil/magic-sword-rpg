#include "raid.h"
#include "../../src/core/scenario_script.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/damage.h"
#include "../../src/rules/game_state.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/new_game.h"
#include "../../src/rules/rest.h"
#include "../../src/rules/world_update.h"
#include "../../src/world/go_way.h"
#include "../../src/world/movement.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>

using namespace BotTuning;

namespace {

constexpr float TICK = static_cast<float>(script::TICK_MS) / 1000.f; // the scenarios' frame
constexpr int LOOK_TICKS = 6; // from one look round to the next
constexpr float GOAL_MOVED = 1.f; // metres a goal goes before a new way is found
constexpr float STALL_SECONDS = 0.5f, STALLED = 0.2f; // it walked so long and came no farther, metres: caught
constexpr float ASIDE_SECONDS = 0.5f; // a step aside when it is caught on a corner...
constexpr float ASIDE_DEG = 137.f; // ...turned so far from the last one
constexpr float EYE_OVER = 1.f; // metres over a monster's feet it looks at

float between(PlanPoint a, PlanPoint b) { return std::hypot(b.x - a.x, b.z - a.z); }

struct Health {
	float share = 0.f; // of the party's whole
	float living = 0.f; // of what those a rest helps can have: a dead one stays dead
	int down = 0;
	bool asleep = false; // one down whom a rest wakes
};

Health healthOf(const Party& party) {
	int now = 0, most = 0, livingMost = 0;
	Health h;
	for (const Character& c : party.members) {
		now += std::max(0, c.health);
		most += c.healthMax;
		if (eats(c))
			livingMost += c.healthMax;
		if (!conscious(c)) {
			h.down++;
			h.asleep = h.asleep || eats(c);
		}
	}
	h.share = static_cast<float>(now) / static_cast<float>(std::max(1, most));
	h.living = static_cast<float>(now) / static_cast<float>(std::max(1, livingMost));
	return h;
}

// Whether a spell is a missile at one monster.
bool strikesOne(const SpellRow& s) {
	return s.target == SpellTarget::Monster &&
		   (s.effect == SpellEffect::Bolt || s.effect == SpellEffect::Burst || s.effect == SpellEffect::Strike);
}

bool heals(const SpellRow& s) { return s.target == SpellTarget::Character && s.effect == SpellEffect::Heal; }

// The party walking to a goal, round what stands in its way.
class Walk {
  public:
	explicit Walk(const WalkGrid& grid) : easy(grid), careful(grid, true) {}

	void forget() { goal.reset(); }
	// The yaw to walk on from `at` to `to`: the way's; where it ends short of it (a bat in a corner, over a rock)
	// straight on.
	float toward(PlanPoint at, PlanPoint to) {
		if (!goal || between(*goal, to) > GOAL_MOVED) {
			goal = to;
			tight = false;
			easy.find(at, to, 0.f);
		}
		walked += TICK;
		if (walked >= STALL_SECONDS) {
			if (between(at, from) < STALLED)
				getLoose(at, to);
			walked = 0.f;
			from = at;
		}
		if (aside > 0.f) {
			aside -= TICK;
			return asideYaw;
		}
		return (tight ? careful : easy).steer(at).value_or(yawToward(at.x, at.z, to.x, to.z));
	}

  private:
	GoWay easy, careful;
	std::optional<PlanPoint> goal;
	bool tight = false; // from cell to cell, no corner cut
	PlanPoint from; // where it was `walked` seconds ago
	float walked = 0.f;
	float aside = 0.f, asideYaw = 0.f;

	// First from cell to cell, then a step aside.
	void getLoose(PlanPoint at, PlanPoint to) {
		if (std::exchange(tight, true)) {
			aside = ASIDE_SECONDS;
			asideYaw = std::fmod(asideYaw + ASIDE_DEG, 360.f);
		}
		careful.find(at, to, 0.f);
	}
};

class Raid {
  public:
	Raid(const RaidMap& where, std::uint64_t seed, std::vector<std::string>& errors)
		: at(where), errors(errors), base(where.map), ground(base, where.decor), walk(WalkGrid(where.map, where.decor)),
		  game(newGameState(where.partyTables, where.party, {.minute = where.minute, .seed = seed})) {
		if (where.alone)
			clearTheRest();
		comeIn();
	}

	RaidResult run() {
		RaidResult result;
		for (const FightGroup& fight : at.fights) {
			result.fights.emplace_back();
			result.end = play(fight, result.fights.back());
			if (result.end != RaidEnd::Won)
				break;
		}
		for (const Character& c : game.party.members)
			result.dead += c.conditions.test(static_cast<size_t>(Condition::Dead)) ? 1 : 0;
		return result;
	}

  private:
	const RaidMap& at;
	std::vector<std::string>& errors;
	IndoorGround base;
	ObstacleGround ground;
	Walk walk;
	GameState game;
	MapState state; // the map's kills, over the rests
	double now = 0.0; // seconds
	int tick = 0;
	int rests = 0;
	float restedTo = 1.f; // the living's health after the last rest
	int aimed = -1; // the monster it fights
	float held = 0.f; // seconds it has let them come

	// Every monster of no fight dead and looted before it starts.
	void clearTheRest() {
		std::map<std::string, int> ordinals;
		for (const PlacedMonster& m : at.map.monsters) {
			const std::string key = lineKey(ordinals, m.id, m.key);
			if (std::ranges::any_of(at.fights, [&](const FightGroup& g) {
					return std::ranges::contains(g.lines, key);
				}))
				continue;
			for (int n = 0; n < m.count; n++)
				state.kills[groupKey(key, n)] = {.x = m.x, .y = m.y, .z = m.z, .looted = true};
		}
	}

	// Through the entrance: the living monsters at their places, whole.
	void comeIn() {
		const FightState::ShapeOf shape = [this](const MonsterRow& row, std::vector<std::string>&) {
			return &at.models.at(row.id);
		};
		game.fight.enter(MonsterGround(at.map), at.tables, at.decor, state, shape, errors);
		const Entrance& e = at.entrance;
		if (const std::optional<Body> body = placeBody(ground, e.x, e.z, e.y))
			game.cam.body = *body;
		else
			errors.push_back("entrance " + e.id + ": no floor to stand on");
		game.cam.yawDeg = e.yawDeg;
		aimed = -1;
		held = 0.f;
		walk.forget();
	}

	// Whether it wants a rest: hurt below `share` or one asleep, and a rest would help (a disease lets none heal).
	[[nodiscard]] bool tired(float share) const {
		const Health h = healthOf(game.party);
		return at.rests && (h.asleep || (h.living < share && h.living < restedTo));
	}

	// Out by the entrance, eight hours, back in.
	void rest() {
		rests++;
		game.fight.store(state);
		game.time.minutes += REST_MINUTES;
		drainParty(at.partyTables, game);
		rested(game.party);
		restedTo = healthOf(game.party).living;
		comeIn();
	}

	[[nodiscard]] FightParty seen() {
		return {&at.tables, &at.partyTables, &game.party, &game.cam.body, game.cam.yawDeg, game.time.minutes};
	}
	[[nodiscard]] PlanPoint here() const { return {game.cam.body.x, game.cam.body.z}; }
	[[nodiscard]] const Monster& monster(int i) const { return game.fight.monsters()[static_cast<size_t>(i)]; }

	RaidEnd play(const FightGroup& fight, FightResult& result) {
		const double began = now;
		const int restsBefore = rests;
		if (tired(REST_BEFORE))
			rest();
		RaidEnd end = RaidEnd::Unfinished;
		while (errors.empty()) {
			const Health h = healthOf(game.party);
			result.down = std::max(result.down, h.down);
			if (h.down == PARTY_SIZE || game.fight.partyDown()) {
				end = RaidEnd::Lost;
				break;
			}
			int goal = nearestOf([&](const Monster& m) { return fight.has(m.key); });
			if (goal < 0) // the fight's are dead: whoever still is after the party, an archer in the next room
				goal = nearestOf([](const Monster& m) { return onParty(m); });
			if (goal < 0 && game.fight.hostile() == 0) {
				end = RaidEnd::Won;
				break;
			}
			if (rests > MAX_RESTS || now - began > FIGHT_SECONDS)
				break;
			if (tired(REST_WITHIN) && !game.fight.enemyNear(here().x, here().z, REST_CLEAR)) {
				rest();
				continue;
			}
			step(goal);
		}
		result.rests = rests - restsBefore;
		result.health = healthOf(game.party).share;
		result.seconds = static_cast<float>(now - began);
		return end;
	}

	// The living monster nearest the party of those that are `wanted`; -1: none.
	[[nodiscard]] int nearestOf(const std::function<bool(const Monster&)>& wanted) const {
		int best = -1;
		float least = 0.f;
		for (int i = 0; std::cmp_less(i, game.fight.monsters().size()); i++) {
			const Monster& m = monster(i);
			if (!m.alive() || !wanted(m))
				continue;
			if (const float d = between(here(), {m.x, m.z}); best < 0 || d < least) {
				best = i;
				least = d;
			}
		}
		return best;
	}

	// The nearest enemy it sees; -1: none. One that lies hidden is not seen, a peaceful one is left alone.
	[[nodiscard]] int look() {
		int best = -1;
		float least = CombatTuning::SHOT_RANGE;
		for (int i = 0; std::cmp_less(i, game.fight.monsters().size()); i++) {
			const Monster& m = monster(i);
			const bool calm = m.row->temper == Temper::Peaceful || m.row->temper == Temper::Timid;
			if (!m.alive() || m.state == MonsterState::Lie || (calm && !threatens(m)))
				continue;
			if (const float d = between(here(), {m.x, m.z});
				d < least && game.fight.sees(seen(), m.x, m.y + EYE_OVER, m.z)) {
				best = i;
				least = d;
			}
		}
		return best;
	}

	void step(int goal) {
		if (tick++ % LOOK_TICKS == 0)
			aimed = look();
		if (aimed >= 0 && !monster(aimed).alive())
			aimed = -1;
		move(goal);
		act();
		game.time.pass(TICK);
		game.fight.update(ground, seen(), TICK);
		static_cast<void>(game.fight.takeEvents());
		drainParty(at.partyTables, game);
		now += TICK;
	}

	void move(int goal) {
		Camera& cam = game.cam;
		std::optional<PlanPoint> to;
		if (aimed >= 0) {
			const Monster& m = monster(aimed);
			const float d = between(here(), {m.x, m.z});
			held = d <= BLOW_AT ? 0.f : held + TICK;
			cam.yawDeg = yawToward(cam.body.x, cam.body.z, m.x, m.z);
			if (held > HOLD_SECONDS)
				to = {m.x, m.z};
		} else {
			held = 0.f;
			if (goal >= 0)
				to = {monster(goal).x, monster(goal).z};
		}
		MoveInput in;
		in.yawDeg = cam.yawDeg;
		if (to) {
			in.yawDeg = walk.toward(here(), *to);
			in.forward = 1.f;
		}
		moveBody(ground, cam.body, in, TICK);
		if (aimed < 0)
			cam.yawDeg = in.yawDeg;
	}

	void act() {
		const int ms = static_cast<int>(now * 1000.0);
		for (int i = 0; i < PARTY_SIZE; i++) {
			if (!conscious(game.party.members[static_cast<size_t>(i)]) || game.fight.recovering(i) > 0.f)
				continue;
			if (at.magic && (heal(i, ms) || (aimed >= 0 && strike(i, ms))))
				continue;
			int who = i;
			if (aimed >= 0)
				game.fight.attack(seen(), who, aimed, ms);
		}
	}

	bool heal(int caster, int ms) {
		int on = -1;
		float least = HEAL_BELOW;
		for (int i = 0; i < PARTY_SIZE; i++) {
			const Character& c = game.party.members[static_cast<size_t>(i)];
			const float share = static_cast<float>(c.health) / static_cast<float>(std::max(1, c.healthMax));
			if (!c.conditions.test(static_cast<size_t>(Condition::Dead)) && share < least) {
				on = i;
				least = share;
			}
		}
		if (on < 0)
			return false;
		const Character& c = game.party.members[static_cast<size_t>(caster)];
		return std::ranges::any_of(c.spells, [&](const std::string& id) {
			const SpellRow* spell = at.tables.spell(id);
			return spell != nullptr && heals(*spell) && c.mana >= spell->mana &&
				   game.fight.cast(seen(), caster, *spell, -1, on, ms);
		});
	}

	// Its quick spell if that is a missile, else the first one it knows.
	[[nodiscard]] const SpellRow* attackSpell(const Character& c) const {
		if (const SpellRow* quick = at.tables.spell(c.quickSpell); quick != nullptr && strikesOne(*quick))
			return quick;
		for (const std::string& id : c.spells)
			if (const SpellRow* spell = at.tables.spell(id); spell != nullptr && strikesOne(*spell))
				return spell;
		return nullptr;
	}

	bool strike(int caster, int ms) {
		const Character& c = game.party.members[static_cast<size_t>(caster)];
		const SpellRow* spell = attackSpell(c);
		if (spell == nullptr || c.mana < spell->mana)
			return false;
		const int resist = monster(aimed).row->resist[static_cast<size_t>(schoolDamage(spell->school))];
		return resist < RESIST_TOO_MUCH && game.fight.cast(seen(), caster, *spell, aimed, -1, ms);
	}
};

} // namespace

RaidResult raid(const RaidMap& where, std::uint64_t seed, std::vector<std::string>& errors) {
	return Raid(where, seed, errors).run();
}
