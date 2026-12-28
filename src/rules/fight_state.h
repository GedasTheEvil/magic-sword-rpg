#ifndef FIGHT_STATE_H
#define FIGHT_STATE_H

// The fight's rules and state (plan monster-combat, design.md Combat; out of game/fight, plan architecture-game-state):
// a map's monsters (src/world/monsters.h), the party's blows and shots (src/rules/combat.h), the missiles in
// flight, the monsters' bites, the corpses and their gold, the map's kills (its MapState, map_state.h), each
// character's recovery; the party's spells in fight_spells.cpp. GL-free: it plays no sound and writes no message, it
// returns events (FightEvent) that the game's Fight (src/game/fight.h) plays. Indoors too (plan bat-cave).
// tests/unit/fight_state_test.cpp.

#include "character.h"
#include "combat.h"
#include "../core/rng.h"
#include "../model/model_info.h"
#include "../world/collision.h"
#include "../world/map_state.h"
#include "../world/monsters.h"
#include "../world/rule_names.h"
#include "../world/monster_row.h"
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The party as a fight sees it this frame.
struct FightParty {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	Party* party = nullptr;
	const Body* body = nullptr;
	float yawDeg = 0.f;
	double minutes =
		0.0; // the game's clock (GameTime::minutes): a spell's buffs last from it (plan magic-normal-spells)
	// plan turn-mode: who acted or let its turn pass this round; no attack is theirs (plan q-skips-archers).
	std::array<bool, PARTY_SIZE> done{};
};

// A ray from the eye (a click or the crosshair): its start and unit direction.
struct ViewRay {
	float x = 0.f, y = 0.f, z = 0.f;
	float dx = 0.f, dy = 0.f, dz = -1.f;
};

// What the fight did that the game shows: a sound to play, a line for the message line.
struct FightEvent {
	enum class Kind {
		Message, // text
		Swing, // a blow
		Hit, // a blow that hit
		Release, // a shot
		ArrowHit, // a shot that hit
		Coins, // a corpse looted
		Bite, // monster bites (or strikes)
		Die, // monster dies
		Notice, // monster notices the party, the first of its kind to (plan wolves: a pack howls once)
		Cast, // a spell cast (plan magic-normal-spells)
		SpellHit, // a spell's missile or blast hit a monster
	};
	Kind kind = Kind::Message;
	int monster = -1; // Bite, Die, Notice
	std::string text; // Message
};

// plan animal-click-no-attack (design.md, Animals): what a click on a living monster says instead of attacking it,
// "Cow can't talk" for a timid one (an animal; Q still attacks it); none: the click attacks.
[[nodiscard]] std::optional<std::string> clickRefusal(const MonsterRow& row);

class FightState {
  public:
	static constexpr float LOOT_REACH = 3.f; // metres from the party to a corpse's edge
	static constexpr float VIEW_HALF_DEG = 35.f; // Q's target: the closest monster within this of the way it looks
	// A villager turned monster (plan village-walkers): its key this and its walker line's (lineKey on the npc id:
	// "walker:villager:2", the second `walker villager` line; plan game-state-complete).
	static constexpr std::string_view VILLAGER_KEY = "walker:";
	// A walker of the region that joins the fight (Villagers::leave).
	struct Joiner {
		const NpcRow* npc = nullptr;
		int walker = 0; // its index among the region's walkers
		float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
		std::string key; // Walker::key; empty: counted among the joiners
	};
	// The model of a monster row (its clips' sizes), loaded once by the game; null (the error added): none, the monster
	// is gone.
	using ShapeOf = std::function<const ModelInfo*(const MonsterRow& row, std::vector<std::string>& errors)>;
	// A monster as shown: its clip and playback (spawned from the fight's random stream), its model.
	struct Shown {
		ModelState state = ModelState::Idle;
		ClipPlayback playback{};
		const ModelInfo* info = nullptr;
	};
	// Who loosed a missile (plan fight-damage-paths): a party member at a monster, or a monster at a character.
	struct Caster {
		enum class Kind : std::uint8_t { Member, Monster };
		Kind kind = Kind::Member;
		int index = 0; // the member, or the monster
		[[nodiscard]] bool monster() const { return kind == Kind::Monster; }
	};
	struct Missile {
		float x = 0.f, y = 0.f, z = 0.f;
		float dx = 0.f, dy = 0.f, dz = 0.f; // unit
		float left = 0.f; // metres to fly
		Caster from;
		int target = -1; // a member's missile: the monster; a monster's: the character (-1: none, or `foe`)
		int foe = -1; // a monster's at a monster (plan monsters-fight-monsters): that one, no character
		int mark = -1; // a spell's: the spell mark it flies at (plan fire-proving-grounds), without a target
		int damage = 0;
		// What it deals: the party's shots physical, its spells their school's (schoolDamage); a monster's its own, the
		// character's resistance cuts it (damageCharacter, damage.h). A monster's arrow flies straight, its spell (any
		// type but physical, plan monster-spells) follows the party and is stopped by what is in the way.
		DamageType type = DamageType::Physical;
		std::vector<DamagePart> extra; // a shot's bow enchantment's damage (plan enchant-weapon-damage)
		bool hits = false;
		// A spell's (plan magic-normal-spells): it flies on its own, stopped by what is in the way (a wall, a tree,
		// the ground); a bolt hits its target only. A spark (MM6-8's, the user 2026-12-16) falls and bounces off the
		// ground and the walls, then lies glowing like a mine: the first monster that comes near takes its damage;
		// unused it fades after SPARK_LIFE. Its dx, dy, dz: its speed, metres a second.
		const SpellRow* spell = nullptr;
		SkillLevel known; // the skill it was cast at: a burst rolls each monster's damage where it goes off
		float life = 0.f; // a spark's seconds left
		bool resting = false; // a spark lying on the ground; a free arrow stuck where it stopped
		// A free shot's (plan free-shot): an arrow at no target. It flies on its own as a spell's missile, straight for
		// SHOT_RANGE, then it falls. The first monster on its path: the to-hit roll with `attack` there (a miss clears
		// `hits`: it flies on and harms nobody); a wall, a tree or the ground: it sticks there `life` seconds.
		bool free = false;
		bool falling = false;
		int attack = 0;
		int pierce = 0; // percent of the monster's armour class that does not count (plan weapon-armour-ranks)
		float speed = 0.f; // metres a second
		float wait = 0.f; // seconds until it starts: a rain's balls one after another (plan magic-master)
		// A spell, the party's or a monster's (plan monster-spells): drawn as a glowing ball of its type's colour.
		[[nodiscard]] bool glows() const { return wait <= 0.f && (spell != nullptr || type != DamageType::Physical); }
	};
	// A glow of a spell that works round or before the party, for the eye alone (plan magic-expert-effects): it flies
	// `left` seconds at its speed over the ground, gone at a wall.
	struct Flare {
		float x = 0.f, y = 0.f, z = 0.f;
		float dx = 0.f, dy = 0.f, dz = 0.f; // metres a second
		float left = 0.f; // seconds
		Skill school = Skill::Fire;
	};
	// A spell's missiles fly this fast, metres a second.
	static constexpr float SPELL_SPEED = 25.f;
	static constexpr float SPARK_SPEED = 11.f, SPARK_UP = 2.f; // a spark's throw: ahead, up
	static constexpr float SPARK_LIFE = 4.f; // real seconds (4 game minutes)
	static constexpr float SPARK_REACH = 0.8f; // metres past a monster's radius a spark goes off
	static constexpr float SPARK_FAN_DEG = 40.f; // the fan's width
	static constexpr float STUCK_SECONDS = 5.f; // a free arrow sticks in a wall or the ground this long
	static constexpr float CONE_HALF_DEG = 30.f; // Icy Breath: the monsters within this of the look (and in sight)
	static constexpr float TURN_HALF_DEG = 60.f; // Turn Undead: the undead within this of the look (and in sight)
	// Plan magic-master. Falling Fire: its balls fall within RAIN_SPREAD metres of the target, denser in the middle,
	// one after another within RAIN_SECONDS, from RAIN_HEIGHT over the ground; each harms all within RAIN_BLAST.
	static constexpr float RAIN_SPREAD = 8.f, RAIN_SECONDS = 4.f, RAIN_HEIGHT = 25.f, RAIN_BLAST = 2.f;
	static constexpr float CLOAK_SECONDS = 3.f; // Burning Cloak: from one burn to the next (in turns: once a round)

	explicit FightState(std::uint64_t seed = 1) : rng_(seed) {}

	// The map's monsters, the kills in its `state` applied (corpses where they fell, the looted gone); none on an empty
	// ground. The model errors go to `errors`. The ground's map outlives the fight's stay on it.
	void enter(
		const MonsterGround& world,
		const Tables& tables,
		const std::vector<Obstacle>& decor,
		const MapState& state,
		const ShapeOf& shapeOf,
		std::vector<std::string>& errors
	);
	// The map's kills, the drains and whether its villagers were provoked, written into its state (plan
	// game-state-complete): on leaving it, before a save.
	void store(MapState& state) const;
	// The walkers join the fight where they stand, all hostile (plan village-walkers, design.md Combat: whatever walks
	// outside can be killed): each a monster of the monsters.tsv `villager` row with its own name, model, texture and
	// size, its kill remembered as the monsters'. The map's state keeps it (provoked: they join at once when the party
	// comes back). Returns walker `first`'s monster (-1: none).
	// `attacked` false (plan reputation): they come of themselves, the party Hated, or only as the corpses they are:
	// the map does not remember it as provoked.
	int join(
		const Tables& tables,
		const std::vector<Joiner>& walkers,
		int first,
		const ShapeOf& shapeOf,
		bool attacked = true
	);
	// The month's bounty (plan monthly-bounties, bounties.h) stands on the region: one more monster of row `id` at (x,
	// z) under `key`, or its corpse as the map's kills say. False: no such row, not on a region.
	bool addBounty(
		const Tables& tables,
		const std::string& id,
		const std::string& key,
		float x,
		float z,
		const ShapeOf& shapeOf
	);
	// It moved on: gone without a corpse or a kill.
	void removeBounty(const std::string& key);
	// The bounty's monster; null: none with that key here.
	[[nodiscard]] const Monster* bounty(const std::string& key) const;
	// Where the party killed an animal that had not gone for it first (plan reputation), since the last call.
	struct Prey {
		float x = 0.f, z = 0.f;
	};
	[[nodiscard]] std::vector<Prey> takePrey();
	// The map's villagers were attacked: they are monsters.
	[[nodiscard]] bool provoked() const;
	// Metres to the edge of the monster Q attacks (attack's target -1); infinity: none.
	[[nodiscard]] float targetDistance(const FightParty& p) const;
	// The map's monsters placed anew, its kills forgotten (the debug key, the scenario's `respawn`).
	void respawn(const Tables& tables, const std::vector<Obstacle>& decor);

	// One update: the monsters move and bite (`bites` false: no blows, plan turn-mode's monsters' walk phase), the
	// missiles fly, the recoveries run down.
	void update(const Ground& ground, const FightParty& p, float seconds, bool bites = true);
	// Only the missiles fly (plan turn-mode: the world stopped between the phases).
	void flyMissiles(const FightParty& p, float seconds);
	// plan turn-mode: every character ready (a new round's attack phase); the living monsters close enough to strike,
	// in order; monster i strikes once.
	void readyAll();
	// Asked once a round: a slowed one that struck in the last round lets this one pass (plan monster-conditions).
	[[nodiscard]] std::vector<int> strikers(const FightParty& p);
	void strike(const FightParty& p, int i);
	// The selected character, if ready and able to make the blow, else the next one after it in party order (wrapping
	// round) that is (plan q-skips-archers), acts on monster `target` (-1: the closest in view): a blow in reach, else
	// a shot. None can: nothing is spent. True when someone acted.
	bool attack(const FightParty& p, int& selected, int target, int now);
	// A shot at no target (plan free-shot), by attack's rule of who acts among those with a ranged weapon worn: an
	// arrow along `ray` (the click's, or the middle of the view); none ready has one: nothing. True when it shot.
	bool shootFree(const FightParty& p, int selected, const ViewRay& ray, int now);
	// Member `member` casts `spell` (plan magic-normal-spells, design.md Magic): a monster spell at monster `monster`
	// (-1: the closest in view), a character spell on member `character` (unless it takes the whole party), the
	// rest round the party. Refused (the message line says why): not known, cannot act, recovering, too little
	// mana, no monster in view. A cast spends the mana and starts the recovery. True when it was cast.
	// A bolt at no monster flies at spell mark `mark` (plan fire-proving-grounds); -1: the closest monster in view,
	// else the closest mark of the spell's. From a `scroll` in the member's pack (plan spell-scrolls, scrolls.h): at
	// its skill, by its rules of who can; the scroll is spent instead of the mana.
	bool cast(
		const FightParty& p,
		int member,
		const SpellRow& spell,
		int monster,
		int character,
		int now,
		const ItemRow* scroll = nullptr,
		int mark = -1
	);
	// Why `spell` cannot be cast here and now (plan magic-master): no open sky, no roof, an enemy near; empty: it can.
	[[nodiscard]] std::string placeRefusal(const FightParty& p, const SpellRow& spell) const;
	// Way Home was cast since the last call: the game takes the party to the town picked.
	[[nodiscard]] bool takeHomeward() { return std::exchange(homeward_, false); }
	// The party gave itself away (a blow, a shot, a spell at a monster, a chest opened): Unseen ends.
	void expose(const FightParty& p);
	// Burning Cloak's burn of all near (turn mode: at the start of the party's attack phase).
	void burnNear(const FightParty& p);
	// The unstruck spell mark the ray hits first, in sight and in a shot's range (plan fire-proving-grounds); -1: none.
	[[nodiscard]] int pickMark(const FightParty& p, const ViewRay& ray) const;
	// The closest unstruck mark within `range` metres, in line and in view (VIEW_HALF_DEG) that `spell` strikes (null:
	// any spell's); -1: none.
	[[nodiscard]] int markInView(const FightParty& p, const SpellRow* spell, float range) const;
	// The map's blocking decor changed, or a door opened: the missiles and the monsters go by it (plan
	// fire-proving-grounds).
	void changeGround(const std::vector<Obstacle>& decor);
	// A missile into the air: the party's shots and spells; a monster's lands on its
	// target character through damageCharacter (damage.h).
	void launch(const Missile& m) { missiles_.push_back(m); }
	// The living monster or the corpse the ray hits first; -1: none.
	[[nodiscard]] int pick(const ViewRay& ray) const;
	[[nodiscard]] bool isCorpse(int i) const;
	// The unlooted corpse nearest the party within LOOT_REACH (the use key loots it); -1: none.
	[[nodiscard]] int corpseInReach(const FightParty& p) const;
	// An item's grid cells (its picture's size: itemCellsOf).
	using CellsOf = std::function<ItemCells(const ItemRow&)>;
	// Takes the corpse's gold into the purse and its item (plan monster-loot) into the grid of member `selected` or the
	// next with room, and removes it, within LOOT_REACH; farther the message line says so. No room: the item stays on
	// it.
	void loot(const FightParty& p, int i, int selected, const CellsOf& cells);
	// Kills the living monster nearest the party (the debug key, the scenario's `kill`): its experience to each.
	void killNearest(const FightParty& p);
	// Whether the map's monsters of these ids (none: any; the villagers turned monster and the month's
	// bounty left out) are all dead, at least
	// one placed (plan village-quests: a kill goal). `keys`: only those whose key begins so (plan fort-steward).
	[[nodiscard]] bool cleared(const std::vector<std::string>& ids, const std::string& keys = {}) const;

	// The living monsters' boxes, for the party's movement.
	void addObstacles(std::vector<Obstacle>& out) const;

	// Per character: the share of its recovery still to wait (0 ready, 1 just acted).
	[[nodiscard]] float recovering(int member) const;
	// The character who is up now: `selected` if it is ready and able to fight (and not `done`), else the first such in
	// party order; -1 none. Whom a "cannot reach" line names.
	[[nodiscard]] int actor(const FightParty& p, int selected) const;

	// The one who acted last and when (GameClock ms): its portrait flashes.
	[[nodiscard]] int acted() const { return acted_; }
	[[nodiscard]] int actedAt() const { return actedAt_; }
	// The whole party is down: main fades out and wakes it at the village.
	[[nodiscard]] bool partyDown() const { return down_; }
	void clearDown() { down_ = false; }
	void markDown() { down_ = true; } // a fall took the last of them (plan fall-damage)
	// The fight's stream: a chest's content rolls on it as a corpse's (plan dungeon-chests).
	[[nodiscard]] Rng& rng() { return rng_; }
	// Whether nothing of the map stands between the party's eye and the point (walls, spell marks, a hill).
	[[nodiscard]] bool sees(const FightParty& p, float x, float y, float z) const;
	// The hour as the map's monsters feel it (plan monster-time-of-day), from the party's clock.
	[[nodiscard]] MonsterHour hour(const FightParty& p) const;

	[[nodiscard]] int alive() const;
	// The living monster nearest the party; null: none.
	[[nodiscard]] const Monster* nearest(const PartySpot& party) const;
	[[nodiscard]] int corpses() const;
	[[nodiscard]] int hostile() const; // living monsters chasing or biting the party
	// A hostile living monster within `distance` metres of (x, z), or one chasing or biting the party: no rest (plan
	// calendar).
	[[nodiscard]] bool enemyNear(float x, float z, float distance) const;

	// What the game draws: the monsters, how each is shown (its playback advances as it is drawn), which are gone
	// (looted, or no model), the missiles in flight.
	[[nodiscard]] const std::vector<Monster>& monsters() const { return monsters_.all; }
	[[nodiscard]] std::vector<Shown>& shown() { return shown_; }
	[[nodiscard]] const std::vector<Shown>& shown() const { return shown_; }
	[[nodiscard]] bool gone(size_t i) const { return gone_[i]; }
	[[nodiscard]] const std::vector<Missile>& missiles() const { return missiles_; }
	[[nodiscard]] const std::vector<Flare>& flares() const { return flares_; }
	// The events since the last call, in order.
	[[nodiscard]] std::vector<FightEvent> takeEvents();

  private:
	[[nodiscard]] int nearestIndex(const PartySpot& party) const; // the living monster; -1: none
	void place(const Tables& tables, const std::vector<Obstacle>& decor);
	// Member `i` is ready, able to fight and not `done`.
	[[nodiscard]] bool mayAct(const FightParty& p, int i) const;
	// Who attacks (plan q-skips-archers): the first that mayAct and `can`, from `selected` on in party order, wrapping
	// round; -1 none.
	[[nodiscard]] int
	attacker(const FightParty& p, int selected, const std::function<bool(const Character&)>& can) const;
	void setUp(size_t i); // monster i shown with its model, its radius and recovery set; no model: gone
	// Monster i as the map's state says: its corpse where it fell, or gone (looted); alive, the drain on it.
	void restore(size_t i);
	void died(const FightParty& p, int i);
	// A landed hit's break roll (plan repair-skill): "; Darius's Spear breaks!" for the message line, empty for none.
	std::string breaks(const FightParty& p, Character& c, int percent);
	void bite(const FightParty& p, int i);
	// Plan monsters-fight-monsters: monster i's blow at monster `foe`; its hit there (`damage` of `type`); its
	// kill, without experience.
	void maul(const FightParty& p, int i, int foe);
	void wound(const FightParty& p, int i, int foe, DamageType type, int damage);
	void landOnMonster(const FightParty& p, const Missile& m);
	[[nodiscard]] bool near(const FightParty& p, const Monster& m) const; // heard and told of
	void land(const FightParty& p, const Missile& m);
	void shoot(const FightParty& p, int i); // monster i's arrow or spell at one of the party (plan village-guards)
	void landOnCharacter(const FightParty& p, const Missile& m); // a monster's missile (plan fight-damage-paths)
	// What a hit or a spell brings on a monster beside its damage (plan monster-conditions).
	struct Affliction {
		MonsterCondition condition = MonsterCondition::Slowed;
		float seconds = 0.f; // before the monster's resistance to the type
		float slow = 1.f; // Slowed: the speed's divisor
		DamageType type = DamageType::Physical;
	};
	[[nodiscard]] static std::optional<Affliction> afflictionOf(const SpellRow& spell, SkillLevel known);
	// The mace's and the staff's stun, rolled for a blow that landed; none: no such weapon, or no luck.
	[[nodiscard]] std::optional<Affliction> weaponStun(const FightParty& p, const Character& c);
	// A landed blow, shot or spell of the party's (blows and shots physical, a spell its school's): the damage less the
	// monster's resistance, the message line ("Ana hits Rat for 4", "... for 2 (50 % resisted)", "Ooze is immune to
	// physical damage"), its death. `extra`: the weapons' damage enchantments (plan enchant-weapon-damage), each part
	// cut by its own type's resistance, the line naming the parts ("Ana hits Rat for 7: 4 physical, 3 fire"). A drain
	// among them (plan alchemy-elements) adds nothing to the hit: startDrain.
	void strike(
		const FightParty& p,
		int target,
		const std::string& who,
		const char* verb,
		int damage,
		DamageType type = DamageType::Physical,
		const std::vector<DamagePart>& extra = {},
		const Affliction* affliction = nullptr
	);
	// The condition on a living monster, its length cut by the resistance to its type. The message's end: "; it is
	// stunned", empty when it did not take or was only renewed.
	static std::string afflict(Monster& m, const Affliction& a);
	// An Afflict spell lands on monster `target` (Heavy Feet, Dread ...): it angers as a hit does, a calm aside.
	void landAffliction(int target, const std::string& who, const Affliction& a);
	// The wasting oils' drains of a landed hit, on a monster that outlives it: cut by the resistance to its type, but
	// at least 1 a tick; none on an immune one. The message line's end: "; it wastes away" (a new drain), "; it is
	// immune to the wasting", empty (a renewed one).
	std::string startDrain(Monster& m, const std::vector<DamagePart>& extra);
	// Member `actor` acted: its recovery starts, its portrait flashes.
	void spend(const FightParty& p, int actor, Blow blow, int now);
	// The cursed one's action came to nothing (fumbles, afflictions.h): its recovery starts all the same.
	// The actor's arrow at `target`, rolled now, landing later: the `nth` of the shot (a bow master's second flies
	// beside).
	void shootAt(const FightParty& p, int actor, int target, int nth);
	bool fumbled(const FightParty& p, int actor, Blow blow, int now);
	// An insane one's blow: a random living monster it can reach, whichever way it looks; none: `fallback`.
	int anyInReach(const FightParty& p, int fallback);
	// A free shot's arrow one step on: false once it is spent (plan free-shot).
	bool flyFree(const FightParty& p, Missile& m, float seconds);
	void stick(Missile& m) const;
	// The free arrow on monster i: the to-hit roll. True when it hit.
	bool hitFree(const FightParty& p, Missile& m, int i);
	[[nodiscard]] int monsterAt(float x, float y, float z) const; // the living monster whose body holds the point; -1
	// --- The party's spells (fight_spells.cpp; plan magic-normal-spells) ---
	// A spell's missile one step on: false once it is spent.
	bool flySpell(const FightParty& p, Missile& m, float seconds);
	bool flySpark(const FightParty& p, Missile& m, float seconds);
	// A monster's (plan monster-spells): it follows the party until it lands.
	bool flyMonsterSpell(const FightParty& p, Missile& m, float seconds);
	// Whether a short step ending at b is blocked: the ground, a wall, a decor's box (a tree).
	[[nodiscard]] bool blocked(float bx, float by, float bz) const;
	void castBolt(const FightParty& p, int member, const SpellRow& spell, SkillLevel known, int monster, int mark);
	// The spell's missile at the point: a spell mark there is struck by its own spell, stops any other. True: the
	// missile is spent (plan fire-proving-grounds).
	bool hitMark(const FightParty& p, const Missile& m, float x, float y, float z);
	[[nodiscard]] bool seesMark(const PartySpot& party, int mark) const;
	void castSparks(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	// Each living monster `reaches` takes the spell's damage, rolled for each; how many.
	int strikeEach(
		const FightParty& p,
		int member,
		const SpellRow& spell,
		SkillLevel known,
		const char* verb,
		const std::function<bool(int)>& reaches
	);
	void castTremor(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	// Plan magic-expert-effects: the ring (through walls, flyers too), the cone ahead (in sight), a burst going off at
	// the point: `struck` (-1: none) and every monster near with a clear line from there.
	void castRing(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	void castCone(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	void burst(const FightParty& p, const Missile& m, int struck, float radius);
	[[nodiscard]] static float burstRadius(const Missile& m);
	[[nodiscard]] bool wayOpen(float ax, float ay, float az, float bx, float by, float bz) const;
	void flyFlares(float seconds);
	// `count` flares from the point over an arc of `arcDeg` round `yawDeg`, `reach` metres in `seconds`.
	void
	flare(float x, float y, float z, float yawDeg, float arcDeg, float reach, float seconds, int count, Skill school);
	void castTurnUndead(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	// Plan magic-master: the balls over the target; every monster in sight ahead; one struck at once.
	void castRain(const FightParty& p, int member, const SpellRow& spell, SkillLevel known, int monster);
	void castSight(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	// Plan magic-master-self: its condition on every enemy in sight ahead.
	void castAfflictAll(const FightParty& p, int member, const SpellRow& spell, SkillLevel known);
	void castStrike(const FightParty& p, int member, const SpellRow& spell, SkillLevel known, int monster);
	// Why a Strike cannot reach the monster: too far, out of sight; empty: it can.
	[[nodiscard]] std::string
	strikeRefusal(const PartySpot& party, const SpellRow& spell, Rank rank, int monster) const;
	// Living monster i stands (not hidden in the mud) in sight within `range` metres and TURN_HALF_DEG of the look.
	[[nodiscard]] bool inSight(const FightParty& p, int i, float range) const;
	void say(std::string text);
	void sound(FightEvent::Kind kind, int monster = -1);
	[[nodiscard]] PartySpot spot(const FightParty& p) const;

	Rng rng_;
	MonsterGround world_;
	std::map<std::string, DeadMonster> kills_; // the map's, as it was entered (MapState::kills)
	std::map<std::string, Wasting> wasting_; // the map's drains, as it was entered (MapState::wasting)
	bool provoked_ = false; // MapState::provoked
	Monsters monsters_;
	std::vector<Shown> shown_;
	std::vector<bool> gone_; // looted: removed
	struct Carried {
		std::string item; // DeadMonster::item
		bool emptied = false;
	};
	std::vector<Carried> carried_; // the corpses' (plan monster-loot)
	std::map<std::string, const ModelInfo*> shapes_; // by row id, from ShapeOf; null: no model
	std::map<std::string, MonsterRow> people_; // the villagers' rows, by npc id (plan village-walkers)
	std::vector<Missile> missiles_;
	std::vector<Flare> flares_;
	std::vector<Obstacle> decor_; // the map's decor boxes: a spell's missile stops at one (plan magic-normal-spells)
	std::array<float, PARTY_SIZE> ready_{}; // seconds each still recovers
	std::array<float, PARTY_SIZE> recovery_{}; // its last recovery's length
	int acted_ = -1, actedAt_ = -1;
	bool down_ = false;
	std::vector<FightEvent> events_;
	std::vector<Prey> prey_;
	bool homeward_ = false;
	float cloakIn_ = 0.f; // seconds to Burning Cloak's next burn; not saved
};

#endif
