#ifndef TURN_MODE_H
#define TURN_MODE_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Turn mode (plan turn-mode, design.md Combat; MM7's, the user 2026-12-16): Enter switches it on and off, anywhere. A
// round has four phases, the party's then the monsters':
// * the party's attack phase: each character able to act acts once, in party order (an attack, a spell, or B to let
//   its turn pass); no walking;
// * the party's walk phase: the party walks up to WALK_STEPS steps of STEP_METRES (an indicator shows the steps left);
//   it ends when they are used up, or on B, an attack or a click on the view;
// * the monsters' attack phase: each monster in reach strikes once, BLOW_SECONDS apart;
// * the monsters' walk phase: every monster that can walk does, for MONSTER_WALK_SECONDS (no blows).
// Between them the world stops (the monsters, the clock, the clips); missiles fly on. GL-free;
// tests/unit/turn_mode_test.cpp.

namespace TurnTuning {
constexpr int WALK_STEPS = 5; // the party's walk phase: this many steps...
constexpr float STEP_METRES = 1.f; // ...of this length
constexpr float BLOW_SECONDS = 0.6f; // the monsters' attack phase: between two monsters' blows (and after the last)
constexpr float MONSTER_WALK_SECONDS = 1.25f; // the monsters' walk phase: the world runs this long, no blows
constexpr float RANGE = 20.f; // metres: the banner names the hostile monsters this near
} // namespace TurnTuning

enum class TurnPhase : std::uint8_t { PartyAttack, PartyWalk, MonsterAttack, MonsterWalk };

class TurnMode {
  public:
	static constexpr int MEMBERS = 4;

	[[nodiscard]] bool on() const { return on_; }
	[[nodiscard]] TurnPhase phase() const { return phase_; }
	// Enter: on (a new round, the party's attack phase first) or off. The message line's text.
	std::string toggle();

	// The party's attack phase: the character whose action waits, the first in party order able to act (`able`) that
	// has not acted this round; none left: the walk phase starts, -1.
	int actor(const std::array<bool, MEMBERS>& able);
	// Member `member` acted (an attack, a spell, B).
	void acted(int member);
	// Turn mode on and `member` has acted this round: no attack is its (plan q-skips-archers).
	[[nodiscard]] bool done(int member) const;

	// The party's walk phase: the metres and the steps (rounded up) still allowed.
	[[nodiscard]] float walkLeft() const { return walkLeft_; }
	[[nodiscard]] int stepsLeft() const;
	// The party walked `metres`: the metres allowed of them (the caller takes the rest back). All used: the monsters'
	// turn.
	float walk(float metres);
	// B, an attack or a click on the view in the walk phase: the monsters' turn.
	void endWalk();
	// What an attack or a spell asked for now meets (plan exploration-topics, out of the exploration): off or in the
	// party's attack phase it goes ahead; in the walk phase it ends the walk, `message` says so; in the monsters'
	// phases it waits.
	struct Action {
		bool allowed = true;
		std::string message; // for the message line; empty: nothing to say
	};
	Action tryAction();
	// The banner over the view while on: the phase, who acts (`actor`'s name; empty: nobody waits), the walk's steps
	// left.
	[[nodiscard]] std::string banner(const std::string& actor) const;

	// The monsters' attack phase: the monsters in reach, in order (the game's, when the phase starts).
	void monstersStrike(std::vector<int> monsters);
	[[nodiscard]] bool strikersSet() const { return strikersSet_; }
	// The monsters' phases, `seconds` on: the monster whose blow is due now (the attack phase), else -1. The attack
	// phase over: the walk phase; the walk phase over: a new round.
	int pass(float seconds);
	// The world's seconds of a frame of `seconds`: the monsters' walk phase's (up to its time left); none in the
	// others.
	[[nodiscard]] float worldSeconds(float seconds) const;

  private:
	void startRound();

	bool on_ = false;
	TurnPhase phase_ = TurnPhase::PartyAttack;
	std::array<bool, MEMBERS> acted_{};
	float walkLeft_ = 0.f;
	std::vector<int> strikers_;
	bool strikersSet_ = false;
	float timer_ = 0.f; // the attack phase: to the next blow; the walk phase: its time left
};

#endif
