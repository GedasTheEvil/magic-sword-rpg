#ifndef WALKERS_H
#define WALKERS_H

#include "collision.h"
#include "monsters.h"
#include "movement.h"
#include "region.h"
#include "tables_fwd.h"
#include "../core/rng.h"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The villagers walking a region (plan village-walkers, design.md Maps): each walks to a random point within its
// radius of its place, or along its path's points in turn (there and back), over the walkable grid (no water, no steep
// slopes, round the houses: the monsters' WalkGrid), stops and stands a while; it waits while the party or another
// walker is in its way. Talked to, it turns to the party. One
// with a target (plan archer-practice) shoots at it for a while, then stands easy, for the eye alone. GL-free;
// tests/unit/walkers_test.cpp. The game draws them (src/game/villagers.h).

namespace WalkerTuning {
constexpr float PAUSE = 4.f; // seconds it stands at a goal (a random part of it more)
constexpr float RADIUS = 0.3f; // metres round its middle: its footprint
constexpr float KEEP_OFF = 0.6f; // metres it keeps between its edge and the party's, or another walker's
constexpr float WAIT_LIMIT = 3.f; // seconds it waits for its way to clear, then it picks another goal
constexpr float STUCK_LIMIT = 1.f; // seconds it pushes at something in its way (plan creatures-fences), then it stands
constexpr float TURN_SPEED = 360.f; // degrees a second it turns towards where it walks
constexpr float ARRIVED = 0.3f; // metres from a point it counts as there
constexpr float TALK_REACH = 2.5f; // metres from the party to a walker's edge for talking (as a door's reach)
constexpr float TALK_HALF_DEG = 60.f; // within this of the way the party looks
// Plan archer-practice: arrows in a round, seconds between two, seconds he stands easy after it.
constexpr int ROUND_MIN = 3, ROUND_MAX = 6;
constexpr float NEXT_MIN = 1.5f, NEXT_MAX = 4.f;
constexpr float EASY_MIN = 20.f, EASY_MAX = 40.f;
constexpr float AFTER_TALK = 8.f; // seconds he stands after a talk
constexpr float LINE_CLEAR = 1.2f; // metres: nobody this near the line of flight, or he holds his shot
constexpr float LINE_PAST = 2.f; // metres past the target the line goes on
constexpr float BOW_HEIGHT = 0.8f; // of his height: where the arrow leaves
constexpr float FACE_HEIGHT = 1.12f; // metres: the middle of the archery_target's face (village.py)...
constexpr float FACE_SCATTER = 0.3f; // ...and how far from it he hits at most
constexpr float PRACTICE_SPEED = 40.f; // metres a second, as the fight's arrows
constexpr float ARROW_OUT = 0.3f; // metres a stuck arrow's middle stays before the face
constexpr float ARROW_STAYS = 20.f; // seconds it sticks there
} // namespace WalkerTuning

// Act: it does its work where it stands; now the archer's practice alone (plan archer-practice).
enum class WalkerState : std::uint8_t { Stand, Walk, Wait, Act };

// The key of one who stays where the party left them (Party::settled), not at a `walker` line's place.
[[nodiscard]] inline std::string settledKey(const std::string& npc) { return npc + "@settled"; }

struct Walker {
	const NpcRow* row = nullptr;
	std::string key; // its walker line's (lineKey on the npc id): "villager:2"; its kill is remembered by it
	float x = 0.f, y = 0.f, z = 0.f; // its feet's middle
	float yawDeg = 0.f; // 0 north, anticlockwise from above (as the model is drawn, less its facing)
	float homeX = 0.f, homeZ = 0.f;
	float radius = 0.f; // its wander round home; 0 with a path: it walks the path
	std::optional<float> watch; // the way it looks while it stands its watch (its line's `yaw`; plan leitis-guards)
	std::vector<PlanPoint> points; // its path's points (home first); empty: it wanders
	int next = 0; // the path point it walks to...
	int step = 1; // ...and which way it goes along the path
	WalkerState state = WalkerState::Stand;
	float timer = 0.f; // seconds left standing; waited so far
	float stuck = 0.f; // seconds it has walked without coming on
	float goalX = 0.f, goalZ = 0.f;
	std::vector<PlanPoint> route; // the cells' middles to the goal, the next last
	// Plan archer-practice: the target he shoots at; the arrows left of the round (Act), and the seconds left of the
	// shot under way (MonsterTuning::SHOT_SECONDS at its start, 0: none).
	bool practises = false;
	PlanPoint target{};
	int arrows = 0;
	float shot = 0.f;
	bool settled = false; // a follower who stays here (plan hirelings), not at a `walker` line's place
};

// An arrow shot at a practice target (plan archer-practice): it harms nobody, the fight knows nothing of it.
struct PracticeArrow {
	std::array<float, 3> at{}, way{}; // its middle; the way it flies, of length 1
	float left = 0.f; // metres to the target; 0: it sticks
	float stays = WalkerTuning::ARROW_STAYS; // seconds it sticks there still
};

// For the game's sounds: an arrow left the bow, or struck the target, at (x, z).
struct PracticeSound {
	bool struck = false;
	float x = 0.f, z = 0.f;
};

class Walkers {
  public:
	Walkers() = default;
	// The region's placed walkers (its `walker` lines; their rows checked by checkRegionIds), standing at their
	// places, with a walk grid over the decor's boxes.
	Walkers(const Region& region, const Tables& tables, const std::vector<Obstacle>& decor, std::uint64_t seed);

	std::vector<Walker> all;

	// Who stands where now (plan hirelings): a walker `away` is not in the streets; one no longer away is back at its
	// place; each of `settled` stands at its point (its own line's walker is away then). True when `all` changed:
	// indices and pointers into it are stale.
	struct Settled {
		const NpcRow* row = nullptr;
		float x = 0.f, z = 0.f;
	};
	bool arrange(
		const Region& region,
		const std::function<bool(const std::string&)>& away,
		const std::vector<Settled>& settled
	);
	// All leave for good (a fight): none comes back by arrange.
	void clear();

	// One update of `seconds` (at most 0.1 counts) on the ground (the region's with the decor's boxes).
	void update(const Region& region, const Ground& ground, const PartySpot& party, float seconds);
	[[nodiscard]] const std::vector<PracticeArrow>& arrows() const { return arrows_; }
	// The practice's sounds since the last call.
	std::vector<PracticeSound> takeSounds() { return std::exchange(sounds_, {}); }
	// Walker i turns to the party, stops and stands (the talk box opens: the world holds still).
	void talkTo(int i, const PartySpot& party);
	// The walker nearest the party within TALK_REACH of its body, within TALK_HALF_DEG of yawDeg; -1: none.
	[[nodiscard]] int inReach(const PartySpot& party, float yawDeg) const;
	// The walker nearest the party within `reach` metres of its body, its middle within halfDeg of yawDeg (Q's target,
	// plan village-walkers); -1: none. Its distance to `distance`.
	[[nodiscard]] int inView(const PartySpot& party, float yawDeg, float reach, float halfDeg, float* distance) const;
	// Their boxes, for the party's movement (they block it, as monsters).
	void addObstacles(std::vector<Obstacle>& out) const;

  private:
	std::vector<Walker> away_; // as they stood at their places
	bool over_ = false;
	WalkGrid grid;
	Rng rng;
	std::vector<PracticeArrow> arrows_;
	std::vector<PracticeSound> sounds_;
	void flyArrows(float seconds);
	// Walker i's practice a step on: a round of arrows, then it stands easy.
	void act(const Region& region, size_t i, const PartySpot& party, float seconds);
	void loose(const Region& region, const Walker& w);
	// Whether nobody, the party or another walker, is near the line from walker i to its target.
	[[nodiscard]] bool lineClear(size_t i, const PartySpot& party) const;
	[[nodiscard]] float between(float least, float most); // random
	void pickGoal(Walker& w);
	[[nodiscard]] bool blocked(size_t i, float aheadX, float aheadZ, const PartySpot& party) const;
};

#endif
