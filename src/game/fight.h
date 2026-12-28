#ifndef FIGHT_H
#define FIGHT_H

// The fight in the game (plan monster-combat, design.md Combat): its rules and state are FightState's
// (src/rules/fight_state.h, in GameState); this draws its monsters with their clips and textures and its arrows, and
// plays its events: the sounds, the message line. main.cpp calls it per frame.

#include "../audio/sound.h"
#include "../core/ui_layout.h"
#include "../model/model_info.h"
#include "../render/animated_model.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/bounty_row.h"
#include "../rules/fight_state.h"
#include "../world/rule_names.h"
#include "../world/monster_row.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

class Fight {
  public:
	using Joiner = FightState::Joiner;
	// `state` (the game state's) outlives it.
	Fight(FightState& state, bool sound);
	Fight(const Fight&) = delete;
	Fight& operator=(const Fight&) = delete;
	Fight(Fight&&) = delete;
	Fight& operator=(Fight&&) = delete;
	~Fight();

	// FightState's, with the models (and their sounds) loaded once and the events played.
	void enter(
		const MonsterGround& world,
		const Tables& tables,
		const std::vector<Obstacle>& decor,
		const MapState& state,
		std::vector<std::string>& errors
	);
	int join(const Tables& tables, const std::vector<Joiner>& walkers, int first, bool attacked = true);
	void addBounty(const Tables& tables, const Bounty& bounty); // plan monthly-bounties
	void respawn(const Tables& tables, const std::vector<Obstacle>& decor);
	void update(const Ground& ground, const FightParty& p, float seconds, bool bites = true);
	// plan turn-mode: only the missiles fly; monster i strikes once (FightState's, with their sounds and messages).
	void flyMissiles(const FightParty& p, float seconds);
	void strike(const FightParty& p, int i);
	bool attack(const FightParty& p, int& selected, int target, int now);
	bool shootFree(const FightParty& p, int selected, const ViewRay& ray, int now); // plan free-shot
	bool cast(
		const FightParty& p,
		int member,
		const SpellRow& spell,
		int monster,
		int character,
		int now,
		const ItemRow* scroll = nullptr, // plan spell-scrolls
		int mark = -1 // plan fire-proving-grounds
	);
	void loot(const FightParty& p, int i, int selected);
	void playHit(); // a trap's (plan traps-secret-doors)
	void playCoins(); // a chest's gold (plan dungeon-chests)
	void killNearest(const FightParty& p);

	// What does not change the fight: the state's.
	[[nodiscard]] const FightState& state() const { return state_; }
	[[nodiscard]] FightState& state() { return state_; }

	// The minimap's dots under Far Sight (plan magic-normal-spells) cast at `rank`: the living monsters; from expert
	// the unlooted corpses too; from master the peaceful ones apart (their own colour).
	void minimapDots(
		Rank rank,
		std::vector<ui::Point>& monsters,
		std::vector<ui::Point>& peaceful,
		std::vector<ui::Point>& corpses
	) const;
	// The monsters' clips a frame on: each frame, drawn or not (plan scenario-skip-view), before draw.
	void pose();
	// Draws the monsters and the arrows (between the opaque world and its water), as pose left them.
	void draw(float eyeX, float eyeZ, float aheadX, float aheadZ) const;
	// An arrow with its middle at `at`, flying along `way` (length 1): the archers' practice (plan archer-practice).
	void drawArrow(const std::array<float, 3>& at, const std::array<float, 3>& way) const;
	// The sounds of a shot leaving the bow and of an arrow that struck.
	[[nodiscard]] const Sound& shotSound(bool struck) const { return struck ? arrowHit_ : release_; }
	// The see-through ones (monsters.tsv `opacity`, plan bog-dead), blended: after the opaque scene and the water.
	void drawGhosts(float eyeX, float eyeZ) const;
	// The world stopped (plan turn-mode: a character's turn): the monsters' clips hold their frame.
	void freeze(bool frozen) { frozen_ = frozen; }
	// The spells' missiles as glowing balls in their school's colour (plan magic-normal-spells): after the opaque
	// scene and the water, as the flames.
	void drawSpells() const;
	// The monsters within range metres of the eye shown as shadow casters (plan realistic-shadows: between
	// ShadowMaps::beginCapture and endCapture), as pose last posed them; nothing advances.
	void castShadows(float eyeX, float eyeZ, float range) const;
	// Monster i at unit size at the origin, turned yawDeg from facing the viewer, as pose last posed it (plan
	// monster-info's picture); false when it has no model.
	bool showPortrait(size_t i, float yawDeg) const;

  private:
	struct Shape; // a model's clips, shared by the rows that use it (plan fast-loading)
	struct Look; // a monster row's clips, texture and sounds
	struct Thrown { // a missile's model (media/models/items/) and its length, metres
		std::unique_ptr<AnimatedModel> model;
		Texture texture;
		float length = 0.f;
	};

	// Row's clips, texture and sounds, loaded once (an error to `errors`: null).
	Look* lookFor(const MonsterRow& row, std::vector<std::string>& errors);
	[[nodiscard]] FightState::ShapeOf shapeOf();
	[[nodiscard]] Look* lookOf(size_t i) const; // monster i's
	void show(size_t i) const; // monster i posed and shown where it stands
	static void loadThrown(Thrown& thrown, const std::string& name, float length);
	static void drawThrown(const Thrown& thrown, const std::array<float, 3>& at, const std::array<float, 3>& way);
	void play(); // the state's events: sounds and messages

	FightState& state_;
	bool sound_ = true;
	bool frozen_ = false;
	std::map<std::string, std::shared_ptr<Shape>> shapes_; // by model and clip set
	std::map<std::string, std::unique_ptr<Look>> looks_; // by row id
	Thrown arrow_;
	std::map<std::string, Thrown> knives_; // what a monster's row throws (MonsterRow::missile, plan bandits-thieves)
	Sound swing_, hit_, release_, arrowHit_, coins_;
	Sound cast_, spellHit_; // plan magic-normal-spells
};

#endif
