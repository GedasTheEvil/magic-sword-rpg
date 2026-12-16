#ifndef TURN_MODE_H
#define TURN_MODE_H

#include <string>
#include <vector>

// Turn mode (plan turn-mode, design.md Combat): Enter stops the world while a living monster is near. The world runs
// only while no character can act (all recovering, or none able): the monsters move and bite as their recoveries end,
// the missiles fly. A character whose recovery ended stops it: its turn waits for the player (an attack, a spell, or a
// walk step: the party walks STEP_SECONDS and the character recovers STEP_RECOVERY). So characters and monsters act in
// the order their recoveries end; B lets a character's turn pass (MM6-8's key) (one that reaches no monster). GL-free;
// tests/unit/turn_mode_test.cpp.

namespace TurnTuning {
constexpr float RANGE = 20.f; // metres: a living monster this near keeps the turn mode on
constexpr float STEP_SECONDS = 0.5f; // a step: the party walks this long, the world runs with it
constexpr float STEP_RECOVERY = 1.5f; // the stepper's recovery after it
constexpr float WAIT_RECOVERY = 1.f; // a character that lets its turn pass (B) recovers this long
} // namespace TurnTuning

// Someone who acts in the turn mode: a character (member 0 to 3) or a monster, its recovery's seconds left.
struct TurnActor {
	int member = -1; // a character's place, or -1
	int monster = -1; // a monster's index, or -1
	float ready = 0.f;

	[[nodiscard]] bool character() const { return member >= 0; }
	bool operator==(const TurnActor&) const = default;
};

// The order they act: the recovery ending first first; on a tie a character before a monster, then by place or index.
[[nodiscard]] std::vector<TurnActor> turnOrder(std::vector<TurnActor> actors);

class TurnMode {
  public:
	[[nodiscard]] bool on() const { return on_; }
	// Enter: on when a living monster is near, off when on. The message line's text.
	std::string toggle(bool monsterNear);
	// Each frame while on: no living monster near switches it off. True when it did.
	bool keep(bool monsterNear);
	// The acting character walks a step (its turn spent).
	void step(int member);
	[[nodiscard]] bool stepping() const { return stepLeft_ > 0.f; }
	// The world's seconds of a frame of `seconds`: all of them while off, while a step runs, while a missile flies or
	// while no character can act; none while a character's turn waits.
	[[nodiscard]] float worldSeconds(float seconds, bool characterReady, bool missileFlying) const;
	// The frame's world seconds passed: a step runs down. The member whose step ended (its recovery starts), else -1.
	int pass(float seconds);

  private:
	bool on_ = false;
	float stepLeft_ = 0.f;
	int stepper_ = -1;
};

#endif
