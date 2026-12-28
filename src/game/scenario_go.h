#ifndef SCENARIO_GO_H
#define SCENARIO_GO_H

// The scenario command `go` (plan scenario-goto): the party walks to a point, a door, a person, a chest or the map's
// bounty by itself,
// along a way on the walk grid (src/world/go_way.h), with its own movement and collision: the runner holds the forward
// key, this turns the party. At a door, a person or a chest it stops where the use key takes it. docs/testing.md.

#include "reach.h"
#include "../core/scenario_script.h"
#include "../world/go_way.h"
#include <functional>
#include <optional>
#include <string>
#include <variant>

class Villagers;
struct GameState;
struct Indoors;
struct Outdoors;
struct Scene;

namespace Scenario {

// What the use key would take: its kind (none: nothing in reach) and its number.
struct GoTaken {
	std::optional<ReachKind> kind;
	int index = -1;
	bool operator==(const GoTaken&) const = default;
};

// The map as `go` reads it; all outlive the step.
struct GoPlaces {
	const std::variant<Outdoors, Indoors>* world = nullptr;
	const Scene* scene = nullptr;
	const Villagers* villagers = nullptr;
	std::function<GoTaken()> use; // what it takes as the party stands and looks
};

class Go {
  public:
	struct Step {
		bool over = false, ok = false;
		std::string detail;
	};
	// One tick of the command: the party turned the way to walk. Over: arrived (`ok`), or `detail` says why not.
	Step step(const script::Command& c, GameState& game, const GoPlaces& places);

  private:
	// Where it goes: the point, and for a door, a person or a chest what the use key must take there.
	struct Goal {
		PlanPoint at{};
		float within = GoTuning::NEAR_ENOUGH; // metres from it a way must lead to
		std::optional<float> floor; // its height, where known
		GoTaken what;
		float seen = 0.f; // above 0: metres from it it stops, looking at it (the bounty, plan monthly-bounties)
	};
	std::optional<GoWay> way;
	std::string key; // the one walked to, of several with the id
	std::string mapDir;
	PlanPoint planned{}; // where the goal was when the way was found
	int ticks = 0, tries = 0;

	std::optional<Goal> find(const script::Command& c, const GameState& game, const GoPlaces& places, std::string& why);
	std::optional<Goal> findDoor(const std::string& id, PlanPoint from, const GoPlaces& places, std::string& why);
	std::optional<Goal> findNpc(const std::string& id, PlanPoint from, const GoPlaces& places, std::string& why);
	// The first way; empty, or why there is none.
	std::string begin(const Goal& goal, const GameState& game, const GoPlaces& places);
	// Stuck, or at the way's end and not there: a way round whatever stands about now.
	void tryAgain(const Goal& goal, PlanPoint at, const GoPlaces& places);
	// One tick along the way.
	Step walk(GoWay& on, const Goal& goal, GameState& game, const GoPlaces& places);
	Step over(bool ok, std::string detail);
};

} // namespace Scenario

#endif
