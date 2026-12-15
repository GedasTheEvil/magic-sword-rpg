#ifndef FIGHT_H
#define FIGHT_H

// The fight in the game (plan monster-combat, design.md Combat): a region's monsters (src/world/monsters.h) drawn
// with their clips and sounds, the party's blows and shots (the rules: src/rules/combat.h), the monsters' bites, the
// corpses and their gold, the kills remembered per map for the session. main.cpp calls it per frame; indoors (no
// monsters yet) it holds none.

#include "../audio/sound.h"
#include "../core/rng.h"
#include "../core/ui_layout.h"
#include "../model/model_info.h"
#include "../render/animated_model.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../world/collision.h"
#include "../world/monsters.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// The party as a fight sees it this frame.
struct FightParty {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	Party* party = nullptr;
	const Body* body = nullptr;
	float yawDeg = 0.f;
};

// A ray from the eye (a click or the crosshair): its start and unit direction.
struct ViewRay {
	float x = 0.f, y = 0.f, z = 0.f;
	float dx = 0.f, dy = 0.f, dz = -1.f;
};

class Fight {
  public:
	static constexpr float LOOT_REACH = 3.f; // metres from the party to a corpse's edge
	static constexpr float VIEW_HALF_DEG = 35.f; // Q's target: the closest monster within this of the way it looks
	// A villager turned monster (plan village-walkers): its key this plus its index among the region's walkers.
	static constexpr int VILLAGER_KEY = 1000000;
	// A walker of the region that joins the fight (Villagers::leave).
	struct Joiner {
		const NpcRow* npc = nullptr;
		int walker = 0; // its index among the region's walkers
		float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	};
	explicit Fight(bool sound, std::uint64_t seed);
	Fight(const Fight&) = delete;
	Fight& operator=(const Fight&) = delete;
	Fight(Fight&&) = delete;
	Fight& operator=(Fight&&) = delete;
	~Fight();

	// The region's monsters (its clips loaded once), the kills remembered for `map` applied; none indoors (null).
	// The model errors go to `errors`.
	void enter(
		const Region* region,
		const Tables& tables,
		const std::vector<Obstacle>& decor,
		const std::string& map,
		std::vector<std::string>& errors
	);
	// The walkers join the fight where they stand, all hostile (plan village-walkers, design.md Combat: whatever walks
	// outside can be killed): each a monster of the monsters.tsv `villager` row with its own name, model, texture and
	// size, its kill remembered as the monsters'. The map remembers it for the session (provoked: they join at once
	// when the party comes back). Returns walker `first`'s monster (-1: none).
	int join(const Tables& tables, const std::vector<Joiner>& walkers, int first);
	// The map's villagers were attacked (this session): they are monsters.
	[[nodiscard]] bool provoked() const;
	// Metres to the edge of the monster Q attacks (attack's target -1); infinity: none.
	[[nodiscard]] float targetDistance(const FightParty& p) const;
	// The map's monsters placed anew, its kills forgotten (the debug key, the scenario's `respawn`).
	void respawn(const Tables& tables, const std::vector<Obstacle>& decor);

	// One update: the monsters move and bite, the missiles fly, the recoveries run down.
	void update(const Ground& ground, const FightParty& p, float seconds);
	// The selected character (or the next ready one in party order) acts on monster `target` (-1: the closest in
	// view): a blow in reach, else a shot, else nothing. True when someone acted.
	bool attack(const FightParty& p, int& selected, int target, int now);
	// The living monster or the corpse the ray hits first; -1: none.
	[[nodiscard]] int pick(const ViewRay& ray) const;
	[[nodiscard]] bool isCorpse(int i) const;
	// The unlooted corpse nearest the party within LOOT_REACH (the use key loots it); -1: none.
	[[nodiscard]] int corpseInReach(const FightParty& p) const;
	// Takes the corpse's gold into the purse and removes it, within LOOT_REACH; farther the message line says so.
	void loot(const FightParty& p, int i);
	// Kills the living monster nearest the party (the debug key, the scenario's `kill`): its experience shared.
	void killNearest(const FightParty& p);

	// Draws the monsters and the missiles (between the opaque world and its water).
	void draw(float eyeX, float eyeZ, float aheadX, float aheadZ);
	// The monsters within range metres of the eye shown as shadow casters (plan realistic-shadows: between
	// ShadowMaps::beginCapture and endCapture), as draw last posed them; nothing advances.
	void castShadows(float eyeX, float eyeZ, float range) const;
	// The living monsters' boxes, for the party's movement.
	void addObstacles(std::vector<Obstacle>& out) const;
	void minimapDots(std::vector<ui::Point>& out) const;

	// Per character: the share of its recovery still to wait (0 ready, 1 just acted).
	[[nodiscard]] float recovering(int member) const;
	// The one who acted last and when (GameClock ms): its portrait flashes.
	[[nodiscard]] int acted() const { return acted_; }
	[[nodiscard]] int actedAt() const { return actedAt_; }
	// The whole party is down: main fades out and wakes it at the village.
	[[nodiscard]] bool partyDown() const { return down_; }
	void clearDown() { down_ = false; }

	[[nodiscard]] int alive() const;
	[[nodiscard]] int corpses() const;
	[[nodiscard]] int hostile() const; // living monsters chasing or biting the party
	// A hostile living monster within `distance` metres of (x, z), or one chasing or biting the party: no rest (plan
	// calendar).
	[[nodiscard]] bool enemyNear(float x, float z, float distance) const;

  private:
	struct Shape; // a model's clips, shared by the rows that use it (plan fast-loading)
	struct Look; // a monster row's clips, texture and sounds
	struct Shown {
		ModelState state = ModelState::Idle;
		ClipPlayback playback{};
		Look* look = nullptr;
	};
	struct Missile {
		float x = 0.f, y = 0.f, z = 0.f;
		float dx = 0.f, dy = 0.f, dz = 0.f; // unit
		float left = 0.f; // metres to fly
		int target = -1, member = 0, damage = 0;
		bool hits = false;
	};
	// What a map's monsters were when the party left: by key, dead (and where) or looted.
	struct Memory {
		struct Dead {
			float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
			bool looted = false;
		};
		std::map<int, Dead> dead;
		bool provoked = false; // its villagers attacked: they are monsters
	};

	void show(size_t i) const; // monster i posed and shown where it stands
	void place(const Tables& tables, const std::vector<Obstacle>& decor);
	// Row's clips, texture and sounds, loaded once (an error to `errors`: null).
	Look* lookFor(const MonsterRow& row, std::vector<std::string>& errors);
	void setUp(size_t i); // monster i shown with its look, its radius and recovery set; no look: gone
	void restore(size_t i); // monster i as the map remembers it: its corpse where it fell, or gone (looted)
	void remember();
	void died(const FightParty& p, int i);
	void bite(const FightParty& p, int i);
	void land(const FightParty& p, const Missile& m);
	[[nodiscard]] PartySpot spot(const FightParty& p) const;

	bool sound_ = true;
	Rng rng_;
	const Region* region_ = nullptr;
	std::string map_;
	Monsters monsters_;
	std::vector<Shown> shown_;
	std::vector<bool> gone_; // looted: removed
	std::map<std::string, std::shared_ptr<Shape>> shapes_; // by model and clip set
	std::map<std::string, std::unique_ptr<Look>> looks_; // by row id
	std::map<std::string, Memory> memory_; // by map name
	std::map<std::string, MonsterRow> people_; // the villagers' rows, by npc id (plan village-walkers)
	std::vector<Missile> missiles_;
	std::array<float, PARTY_SIZE> ready_{}; // seconds each still recovers
	std::array<float, PARTY_SIZE> recovery_{}; // its last recovery's length
	int acted_ = -1, actedAt_ = -1;
	bool down_ = false;
	std::unique_ptr<AnimatedModel> arrow_;
	Texture arrowTexture_;
	Sound swing_, hit_, release_, arrowHit_, coins_;
};

#endif
