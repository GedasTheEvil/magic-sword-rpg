#ifndef MONSTERS_H
#define MONSTERS_H

#include "collision.h"
#include "indoor.h"
#include "monster_hours.h"
#include "movement.h"
#include "region.h"
#include "spell_marks.h"
#include "tables_fwd.h"
#include "rule_names.h"
#include "walk_grid.h"
#include "../core/rng.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The monsters of a region that move (plan monster-combat, design.md Combat, Monster behaviour), GL-free: they wander
// near their place, notice the party by sight (line of sight over the ground) or a hit, chase it over the walkable
// grid (water and steep slopes block, the decor's boxes too), bite in reach on their recovery, flee by their nerve,
// go home after losing the party; bats fly at a height and swoop. Timid ones (plan village-animals: farm animals,
// birds) never start a fight: the party within their shy distance, or a hit on one of their kind, they flee (a bird
// takes wing and lands where it lost the party, a farm animal goes home). The one hit fights back while it has half its
// health or more, below that it flees too (plan animals-fight-back). A herd (deer, stag) runs together (plan
// forest-wildlife). Indoors (plan bat-cave) the same over the sectors'
// floors: walls block sight, and the flyers too, which find their way as the walkers do. The rules of a bite or a blow
// (rolls, health, experience) are src/rules/combat.h's: the game joins them (main.cpp). tests/unit/monsters_test.cpp
// checks them.

namespace MonsterTuning {
constexpr float GIVE_UP = 10.f; // seconds a chaser keeps on after losing sight of the party, then goes home
constexpr float HOME_SLACK = 1.5f; // metres from its place it counts as home
constexpr float SETTLE_SPEED = 0.8f; // metres a second one with a `yaw` steps the rest of the way to its exact place
constexpr float SETTLE_TURN = 90.f; // ...degrees a second it turns to look its way
constexpr float WANDER_PAUSE = 3.f; // seconds it stands between two wanders (a random part of it more)
constexpr float WANDER_PACE = 0.4f; // a wander walks at this share of its speed
constexpr float PATH_AGE = 0.5f; // seconds between two path searches while it chases
constexpr int PATH_SEARCHES = 2; // path searches in one update: a pack shares them out over some frames
constexpr float HELD_LIMIT = 1.f; // seconds it is held off a point of its way (another stands there), then the next one
constexpr float NO_WAY_AGE = 1.5f; // ...where there was no way to the goal (plan creatures-fences)
constexpr float FLY_HEIGHT = 2.5f; // metres a flyer cruises over the ground...
constexpr float SWOOP_HEIGHT = 1.2f; // ...and swoops down to, its feet over the party's, to bite
constexpr float CLIMB_SPEED = 2.5f; // metres a second a flyer rises or swoops
constexpr float DIE_SECONDS = 1.5f; // the death clip's time; then it lies as a corpse
constexpr float TERRITORY = 3.f; // metres past its wander a territorial one follows the party, from its place
constexpr float HURT_SECONDS = 0.3f; // the hurt flash after a blow
constexpr float FLEE_WARY = 0.25f; // a wary one flees below this share of its health...
constexpr float FLEE_COWARD = 0.5f; // ...a coward below this
constexpr float FLEE_STEP = 10.f; // metres a fleeing one aims away from the party
constexpr float FLEE_KEEP = 0.8f; // seconds it keeps to a way out it chose, straight away being shut
constexpr float FLEE_GAIN = 0.5f; // metres farther from the party a way out must lead, or it stands cornered
constexpr float BIRD_WALK = 0.12f; // a bird on the ground walks at this share of its (flying) speed
constexpr float TAKE_WING = 4.f; // metres over the ground a bird flees at (plan village-animals)
constexpr float CORPSE_DRAFT = 0.16f; // metres a floating corpse lies under the water's face (plan bog-dead)
constexpr float FLOAT_SPEED = 0.3f; // metres a second it comes up at
constexpr float WASTE_SECONDS = 30.f; // a drain's length from the last hit (plan alchemy-elements)...
constexpr float WASTE_TICK = 3.f; // ...its health lost once every so many seconds
constexpr float SHOT_SECONDS = 1.2f; // a shot with the bow, drawn to lowered (plan village-guards)...
constexpr float SHOT_AFTER = 0.4f; // ...the arrow leaves this long before its end
constexpr float KEEP_SLACK =
	1.4f; // an archer that backs off goes on to this many times its `keep` (plan bandits-thieves)
constexpr float PACK_CALL = 25.f; // metres round a pack's one that notices the party its kin come along (plan wolves)
constexpr float HERD_CALL = 20.f; // metres round one that runs its herd runs with it (plan forest-wildlife)
// Plan monsters-fight-monsters.
constexpr float FOE_LOOK = 0.4f; // seconds between two looks for an enemy among the monsters...
constexpr float FOE_NEAR = 80.f; // ...while the party is this near, metres
constexpr float FOE_PARTY =
	3.f; // metres nearer an enemy has to be than the party it noticed too, to be taken before it
// Plan wolves-hunt-deer.
constexpr float HUNT_SEEN = 60.f; // metres from the party's eye it sees the hunter and the prey within
constexpr float HUNT_SECONDS = 15.f; // a hunt's length...
constexpr float HUNT_HOLD = 4.f; // ...and at least this much more from a bite that landed
constexpr float HUNT_UNSEEN = 3.f; // seconds the party sees neither of them until it ends
constexpr float HUNT_LOST = 1.f; // seconds the prey is out of the whole pack's sight until it ends
constexpr float HUNT_REST = 180.f; // seconds a pack rests after a hunt
constexpr float HUNT_PARTY = 8.f; // metres: the party this near is taken before the prey
constexpr float HUNT_BOLT = 7.f; // metres from the hunter the prey notices it and runs...
constexpr int HUNT_LATE = 25; // ...but in so many hunts of a hundred too late, at the first bite
constexpr float LAMED_SECONDS = 6.f; // a hunter's bite slows its prey for so long...
constexpr float LAMED = 2.f; // ...by this divisor: outrun, it is pulled down
constexpr float RISE_SECONDS = 2.4f; // from lying in the mud to standing (plan bog-dead)
// Plan monster-conditions.
constexpr float SLOWED_RECOVERY = 2.f; // a slowed one waits this many times longer between two bites
constexpr float CONDITION_LEAST = 1.f; // seconds: a condition shorter than this does not take
// Each further stun, hold, fright or calm on the same monster lasts half the one before; one free of it this long, real
// seconds, has forgotten them. So nothing is kept out of a fight without end.
constexpr float HARDENED_SECONDS = 60.f;
} // namespace MonsterTuning

// The map the monsters live on (plan bat-cave): a region's ground or an indoor map's sectors; none: no monsters.
class MonsterGround {
  public:
	MonsterGround() = default;
	explicit MonsterGround(const Region& region) : region_(&region) {}
	// `marks`: the map's spell marks (plan fire-proving-grounds), which block sight while they stand; null: none.
	explicit MonsterGround(const IndoorMap& map, SpellMarks* marks = nullptr) : indoor_(&map), marks_(marks) {}
	[[nodiscard]] bool empty() const { return region_ == nullptr && indoor_ == nullptr; }
	[[nodiscard]] const Region* region() const { return region_; }
	[[nodiscard]] const IndoorMap* indoor() const { return indoor_; }
	[[nodiscard]] SpellMarks* marks() const { return marks_; }
	// Outdoors flyers fly straight over everything; indoors the walls stop them, they find their way as walkers.
	[[nodiscard]] bool openSky() const { return region_ != nullptr; }
	// Its `monster` lines.
	[[nodiscard]] const std::vector<PlacedMonster>& placed() const;
	// The floor under (x, z) for something at height y: outdoors the ground; indoors the highest floor at most a step
	// over y; none: no floor there.
	[[nodiscard]] std::optional<float> floorUnder(float x, float y, float z) const;
	// floorUnder, or y where there is no floor.
	[[nodiscard]] float floorAt(float x, float y, float z) const { return floorUnder(x, y, z).value_or(y); }
	// The top of the room over the floor at (x, floor, z): outdoors far up.
	[[nodiscard]] float ceilingAt(float x, float floor, float z) const;
	// Whether the line from a to b is clear: outdoors over the ground (sampled every metre), indoors inside the rooms
	// (openLine) and past the standing spell marks.
	[[nodiscard]] bool openLine(float ax, float ay, float az, float bx, float by, float bz) const;
	[[nodiscard]] bool clear(float ax, float ay, float az, float bx, float by, float bz) const;
	// Whether the point is in the open air: outdoors over the ground, indoors inside a room (plan free-shot).
	[[nodiscard]] bool openAt(float x, float y, float z) const;
	// Whether something at height y, over the ground, is under the map's water (plan free-shot).
	[[nodiscard]] bool underWater(float y) const;
	// The water over the ground at height `ground`, metres; 0 where it is dry (plan bog-dead).
	[[nodiscard]] float waterOver(float ground) const;
	// (x, z) kept off a region's edge; indoors as is (the walls keep a monster in).
	void keepIn(float& x, float& z) const;

  private:
	[[nodiscard]] std::optional<float> waterLevel() const; // its height; none: a dry map
	const Region* region_ = nullptr;
	const IndoorMap* indoor_ = nullptr;
	SpellMarks* marks_ = nullptr;
};

enum class Nerve : std::uint8_t; // monster_row.h

// Whether a monster of this nerve flees at this health (design.md Combat, Nerve).
[[nodiscard]] bool flees(Nerve nerve, int health, int healthMax);

// Lie, Rise (plan bog-dead, MonsterRow::rise): hidden in the mud or under water; standing up.
// Shoot (plan village-guards, MonsterRow::shotRange): standing, the bow drawn and loosed.
enum class MonsterState : std::uint8_t { Idle, Wander, Chase, Attack, Flee, Home, Dead, Lie, Rise, Shoot };

struct Monster;
// The queries the AI, the fight and the info screen use, never the timers themselves.
[[nodiscard]] bool hasCondition(const Monster& m, MonsterCondition c);
[[nodiscard]] bool onParty(const Monster& m); // chasing, attacking or shooting at the party
[[nodiscard]] bool threatens(const Monster& m); // hostile, or on the party just now (an animal that fights back)
[[nodiscard]] bool canAct(const Monster& m); // it may bite or shoot (turned, stunned, calmed ...: it does not)
[[nodiscard]] bool helpless(const Monster& m); // stunned or held: it stands where it is
[[nodiscard]] float speedFactor(const Monster& m); // the share of its speed it walks at
[[nodiscard]] float recoveryFactor(const Monster& m); // how much longer it waits between two bites
[[nodiscard]] bool flees(const Monster& m); // turned or frightened: it flees while the party is in sight
[[nodiscard]] bool hunting(const Monster& m); // after its prey (plan wolves-hunt-deer)
[[nodiscard]] bool calmed(const Monster& m); // it leaves the party alone and does not notice it

constexpr int THE_PARTY = -1; // a monster's foe, or who struck it: the party, not a monster's index

struct Monster {
	const MonsterRow* row = nullptr;
	// Its stable key (plan game-state-complete; groupKey, map_lines.h): its line's key and its number in the group; a
	// villager's its walker line's (FightState::VILLAGER_KEY). Kills are remembered by it (plan monster-combat).
	std::string key;
	// Plan monthly-bounties: the month's bounty, on no line of the map. It stands from the start, goes back to its
	// place from every chase and flight, and no quest counts it.
	bool bounty = false;
	float x = 0.f, y = 0.f, z = 0.f; // its feet's middle
	float yawDeg = 0.f; // the way it looks: 0 north, anticlockwise from above (as the model is drawn, less facing)
	float homeX = 0.f, homeZ = 0.f;
	float wander = 0.f; // metres round its place it wanders: its map line's, else its row's (plan village-animals)
	// Plan town-horses: its map line's yaw. It stands at its place looking that way: nothing pushes it off, and after a
	// flight it steps back to it.
	std::optional<float> standYaw;
	float radius = 0.5f; // metres: its footprint round its middle (the game sets it from the model)
	float recovery = 2.f; // seconds between its bites (combat.h's monsterRecovery)
	int health = 1;
	MonsterState state = MonsterState::Idle;
	bool hostile = false; // its temper hostile, or a peaceful one attacked
	// Plan animals-fight-back: it fled and is not calm at its place yet: an animal struck now does not fight, healed or
	// not.
	bool scared = false;
	// Plan reputation (a sacred forest's animals): whether the party struck it or its kind (`struck`), and did so
	// before it went for the party (`prey`).
	bool struck = false, prey = false;
	// Plan monsters-fight-monsters: whom it chases, attacks, shoots at or flees (its state): a monster's index or
	// THE_PARTY.
	int foe = THE_PARTY;
	float foeLook = 0.f; // seconds until it looks for an enemy again
	// Seconds it still fights for the party: it leaves the party alone and goes for those that threaten it. No spell
	// casts it yet (Bound Will, plan magic-grandmaster).
	float fightsFor = 0.f;
	// Plan wolves-hunt-deer: its hunt after `foe`, never saved. `left` above 0: it hunts.
	struct Hunt {
		float left = 0.f; // seconds
		float rest = 0.f; // seconds until it hunts again
		float unseen = 0.f; // seconds since the party saw it or its prey
		float bolt = 0.f; // metres from it the prey notices it
	} hunt;
	float ready = 0.f; // seconds until it can bite again
	float lost = 0.f; // seconds since it last saw the party, chasing
	float timer = 0.f; // seconds left of a pause (idle), the death clip (dead), a shot (shoot)
	float goalX = 0.f, goalZ = 0.f; // where it walks: a wander's goal, home
	float flyHeight = 0.f; // a flyer: its feet over the ground
	float risen = 1.f; // 0 lying in the mud, 1 standing (plan bog-dead): the rise clip's place
	bool aloft = false; // on the wing: a flyer always, a bird while it flees and until it lands (plan village-animals)
	float hurt = 0.f; // seconds left of the hurt flash
	std::array<float, MONSTER_CONDITIONS> timers{}; // seconds left of each MonsterCondition, 0: not under it
	float slow = 1.f; // what its speed is divided by (MonsterCondition::Slowed)
	// How often each condition took and the seconds until that is forgotten (HARDENED_SECONDS).
	struct Hardened {
		int times = 0;
		float left = 0.f;
	};
	std::array<Hardened, MONSTER_CONDITIONS> hardened{};
	bool strayed = false; // a condition drove it off: once that is over it goes home
	bool skipsRound = false; // turn mode: slowed, it struck this round and lets the next one pass
	int waste = 0; // the health a tick of its drain takes (MonsterCondition::Wasting; plan alchemy-elements)
	std::vector<PlanPoint> path; // the cells' middles to the goal, the next last
	float pathAge = 0.f; // seconds until it searches its way anew
	float toNext = 0.f, held = 0.f; // the nearest it came to its way's next point; seconds since it came nearer
	// It stands, whatever its state: no way on (a fence, a corner; plan creatures-fences), or an archer that waits to
	// shoot.
	bool halted = false;
	bool backing = false; // an archer on its way back to its distance (MonsterRow::keep, plan bandits-thieves)

	// Its way found anew at the next step.
	void forgetWay() {
		path.clear();
		pathAge = 0.f;
	}

	void setCondition(MonsterCondition c, float seconds) { timers[static_cast<size_t>(c)] = seconds; }

	// Plan monster-conditions: the condition for `seconds`, `divisor` a slow's; one already on it is renewed, never
	// added to (the longer time, the larger divisor stay). Halved each time (HARDENED_SECONDS), a slow aside. A calm
	// ends a fright and the other way round. False: too short (CONDITION_LEAST), it does not take.
	bool suffer(MonsterCondition c, float seconds, float divisor = 1.f);

	// A drain of `amount` health a tick for WASTE_SECONDS: one already on it is renewed, not added to (the stronger
	// amount stays), its next tick when it was due. True when it had none.
	bool startWasting(int amount);

	[[nodiscard]] bool alive() const { return state != MonsterState::Dead; }
	// Its death clip is over: it lies as a corpse, clicked to loot.
	[[nodiscard]] bool corpse() const { return state == MonsterState::Dead && timer <= 0.f; }
};

// Where one that is fought is, the party or a monster (plan monsters-fight-monsters), as the monsters see it.
struct Spot {
	float x = 0.f, feet = 0.f, z = 0.f;
	float eye = 0.f;
	bool unseen = false; // plan magic-master: no monster notices it, one after it forgets it
	float radius = BodyTuning::RADIUS; // metres: its footprint
};
using PartySpot = Spot; // the party's
[[nodiscard]] Spot spotOf(const Monster& m); // a monster's

// What a monster did in one update, for the game: a bite to roll (`foe`: at whom), a sound to play.
struct MonsterEvent {
	// Wasted: a drain killed it (plan alchemy-elements); Shot: its arrow leaves (plan village-guards).
	enum class Kind : std::uint8_t { Bite, Noticed, Wasted, Shot };
	Kind kind = Kind::Bite;
	int monster = 0; // its index
	int foe = THE_PARTY;
};

class Monsters {
  public:
	Monsters() = default;
	// The map's placed monsters (its `monster` lines, a group spread over its radius, a sunflower spiral), with
	// their walk grid over the decor's boxes. The game sets each one's radius and recovery.
	Monsters(const MonsterGround& world, const Tables& tables, const std::vector<Obstacle>& decor, std::uint64_t seed);

	std::vector<Monster> all;
	// The hour now (plan monster-time-of-day): what they notice hangs on it. The game sets it before each update.
	MonsterHour hour;
	// Metres monster m notices within at this hour: its row's `sight`; `rise` for one that lies hidden.
	[[nodiscard]] float sight(const Monster& m) const;
	[[nodiscard]] float riseRange(const Monster& m) const;

	// The ways over the map found anew (plan fire-proving-grounds): a door stands open, roots are burnt away.
	void findWays(const MonsterGround& world, const std::vector<Obstacle>& decor);

	// One update of `seconds` (at most 0.1 counts) on the ground (the map's, with the decor's boxes): returns the
	// bites, the monsters that noticed the party and those a drain killed.
	std::vector<MonsterEvent>
	update(const MonsterGround& world, const Ground& ground, const PartySpot& party, float seconds, Rng& rng);
	// A blow of `damage` on monster i: its health down, the hurt flash; it and those near that see it turn on the party
	// (a peaceful one's kind turns hostile; an animal fights back or flees, its kind flees). True when it died.
	// `by` a monster (plan monsters-fight-monsters): it and its calm kin near go for that one, or flee it; nobody turns
	// on the party for it.
	bool hit(const MonsterGround& world, int i, int damage, int by = THE_PARTY);
	// Where the one monster i is after stands: a monster, else the party.
	[[nodiscard]] Spot targetOf(int i, const PartySpot& party) const;
	// Whether monster `a` attacks monster `b` where it sees it: its row's `enemies`, or `a` fights for the party.
	[[nodiscard]] static bool isEnemy(const Monster& a, const Monster& b);
	// Monster m joins the fight hostile, on the party at once (a villager attacked, plan village-walkers); its key as
	// given. Returns its index.
	int join(Monster m);
	// One more than the map's own, calm at (x, z) under `key` (plan monthly-bounties). Returns its index.
	int add(const MonsterGround& world, const MonsterRow& row, std::string key, float x, float z);
	// Kills monster i at once (the death clip, then its corpse).
	void kill(int i);
	// Whether monster i has the one it is after (`target`) in its shot's range: past its reach, in sight.
	[[nodiscard]] bool mayShoot(const MonsterGround& world, int i, const Spot& target) const;
	// Whether monster i sees the point (fromY: its eye) over the ground, within its sight.
	[[nodiscard]] bool sees(const MonsterGround& world, int i, float x, float eye, float z) const;
	// The living monster nearest the party in front of it (within `range` metres of the party, its middle in a cone of
	// halfDeg round yawDeg, in sight over the ground); -1: none.
	[[nodiscard]] int
	nearestInView(const MonsterGround& world, const PartySpot& party, float yawDeg, float halfDeg, float range) const;
	// Metres from the edge of the one there to monster i's, in plan.
	[[nodiscard]] float distanceTo(const Spot& from, int i) const;

  private:
	WalkGrid grid;
	int searches = 0; // path searches left in this update
	struct Step; // one monster in one update: its steps, monsters.cpp
	// The living ones keep out of each other and out of the party (circles in plan).
	void keepApart(const Ground& ground, const PartySpot& party);
	void walk(
		const MonsterGround& world,
		const Ground& ground,
		Monster& m,
		float toX,
		float toZ,
		float speed,
		float seconds
	) const;
	// Pushed by (dx, dz) as far as the walls let it, and not over a cliff's edge (plan creatures-fences).
	void shove(const Ground& ground, Monster& m, float dx, float dz, bool byParty) const;
	// A step of its way to `to`, round what stands between; no way there: to the nearest place, where it halts. `anew`:
	// the goal moves, the way is searched again every PATH_AGE.
	void walkRound(
		const MonsterGround& world,
		const Ground& ground,
		Monster& m,
		PlanPoint to,
		bool anew,
		float speed,
		float seconds
	);
	void flee(const MonsterGround& world, const Ground& ground, Monster& m, const Spot& from, float seconds) const;
	// Where it flees to when straight away is shut: the way that brings it farthest; none: cornered.
	[[nodiscard]] std::optional<PlanPoint> wayOut(const Monster& m, const Spot& from) const;
	static void turnOn(Monster& m);
	// The one struck: turnOn, but an animal with half its health or more left goes for the party.
	static void fightBack(Monster& m);
	// Goes for monster `foe`, or runs from it (its nerve; an animal: a mere witness, not `struck`, always).
	static void turnAt(Monster& m, int foe, bool struck);
	// The nearest enemy monster i sees, its distance to `away`; THE_PARTY: none.
	[[nodiscard]] int nearestFoe(const MonsterGround& world, int i, float& away) const;
	void dropFoe(Monster& m) const; // its foe is dead, or its fight for the party over: it goes home
	// The calm ones of its family near the pack monster that just noticed the party come along (plan wolves).
	void callPack(const Monster& caller);
	// Plan wolves-hunt-deer (monsters_hunt.cpp): calm monster i with its calm kin near goes for the nearest prey it
	// sees, if the party sees both. False: no hunt.
	bool startHunt(const MonsterGround& world, int i, const PartySpot& party, Rng& rng);
	// One step of its hunt: the prey startled, the end, or the party taken first.
	void followHunt(
		const MonsterGround& world,
		int i,
		const PartySpot& party,
		float seconds,
		std::vector<MonsterEvent>& events
	);
	// The calm ones of its herd near one that takes flight run along, from the same `foe` (plan forest-wildlife).
	void callHerd(const Monster& caller, int foe);
};

// Turns the world point (x, z) seen from (fromX, fromZ) into a yaw: 0 north, anticlockwise from above.
[[nodiscard]] float yawToward(float fromX, float fromZ, float x, float z);

#endif
