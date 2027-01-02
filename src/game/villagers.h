#ifndef VILLAGERS_H
#define VILLAGERS_H

// The villagers walking a region in the game (plan village-walkers, design.md Maps): the walkers' rules
// (src/world/walkers.h) drawn with their walk and idle clips, an archer's shot (media/models/villagers/), picked by a
// click, talked to by the use key. main.cpp calls it per frame; indoors it holds none.

#include "fight.h"
#include "../model/model_info.h"
#include "../render/animated_model.h"
#include "../render/textures.h"
#include "../rules/character.h"
#include "../world/collision.h"
#include "../world/walkers.h"
#include "../world/monster_row.h"
#include <array>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class Villagers {
  public:
	Villagers() = default;
	Villagers(const Villagers&) = delete;
	Villagers& operator=(const Villagers&) = delete;
	Villagers(Villagers&&) = delete;
	Villagers& operator=(Villagers&&) = delete;
	~Villagers();

	// The region's walkers (their clips loaded once); none indoors (null). The model errors go to `errors`.
	void enter(
		const Region* region,
		const Tables& tables,
		const std::vector<Obstacle>& decor,
		std::vector<std::string>& errors
	);
	// The hired and the followers off the streets of `map` (its folder's name), those back or settled on them (plan
	// hirelings): called on entering and each frame.
	void arrange(const Party& party, std::string_view map, const Tables& tables);
	void update(const Ground& ground, const PartySpot& party, float seconds);
	// The walker the ray hits first; -1: none.
	[[nodiscard]] int pick(const ViewRay& ray) const;
	// The walker in talking reach of the party, looking yawDeg; -1: none.
	[[nodiscard]] int inReach(const PartySpot& party, float yawDeg) const;
	// The walker Q attacks, looking yawDeg (FightState::VIEW_HALF_DEG, CombatTuning::SHOT_RANGE); -1: none. Its
	// distance to `distance`.
	[[nodiscard]] int inView(const PartySpot& party, float yawDeg, float& distance) const;
	// All the walkers leave the streets to join the fight (plan village-walkers: one attacked turns them all): who
	// they are and where they stand. None walk on.
	std::vector<FightState::Joiner> leave();
	// That one alone (plan bandit-lair: an outlaw is nobody's neighbour).
	std::vector<FightState::Joiner> leaveAlone(int i);
	// Only those among the map's kills (plan reputation: killed while the party was Hated): they are its corpses, and
	// walk no more once the others are at peace again.
	std::vector<FightState::Joiner> leaveDead(const std::map<std::string, DeadMonster>& kills);
	// Walker i turns to the party for a talk; its row.
	const NpcRow& talkTo(int i, const PartySpot& party);
	[[nodiscard]] int count() const { return static_cast<int>(walkers_.all.size()); }
	[[nodiscard]] const Walker& walker(int i) const { return walkers_.all[static_cast<size_t>(i)]; }
	// The archers' practice (plan archer-practice): their arrows, and the sounds since the last call.
	[[nodiscard]] const std::vector<PracticeArrow>& arrows() const { return walkers_.arrows(); }
	std::vector<PracticeSound> takeSounds() { return walkers_.takeSounds(); }
	void addObstacles(std::vector<Obstacle>& out) const;

	// Their clips a frame on: each frame, drawn or not (plan scenario-skip-view), before draw.
	void pose();
	void draw(float eyeX, float eyeZ, float aheadX, float aheadZ) const;
	// The walkers within range metres of the eye as shadow casters, as pose last posed them.
	void castShadows(float eyeX, float eyeZ, float range) const;
	// Walker i at unit size at the origin, turned yawDeg from facing the viewer (plan monster-info's picture); false
	// when it has no model.
	bool showPortrait(size_t i, float yawDeg) const;

  private:
	struct Look {
		ModelInfo info;
		ClipModels clips;
		Texture texture;
	};
	struct Shown {
		ModelState state = ModelState::Idle;
		ClipPlayback playback{};
		float pace = 1.f; // of its idle clip
		Look* look = nullptr;
	};
	const Region* region_ = nullptr;
	Walkers walkers_;
	std::vector<Shown> shown_;
	std::map<std::string, std::unique_ptr<Look>> looks_; // by model and texture

	void dress(std::vector<std::string>& errors); // shown_ anew for walkers_.all
	void show(size_t i) const;
};

#endif
