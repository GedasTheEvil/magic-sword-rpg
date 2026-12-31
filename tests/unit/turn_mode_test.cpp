// Turn mode (plan turn-mode, MM7's phases): on and off by Enter, the party's attack phase (each able character once,
// in party order), its walk phase (the steps allowed, ended early), the monsters' attack phase (one blow each, apart)
// and walk phase (the world runs), then a new round.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/turn_mode.h"
#include <array>
#include <vector>

namespace {

constexpr std::array<bool, TurnMode::MEMBERS> ALL = {true, true, true, true};

} // namespace

TEST_CASE("turn mode: Enter switches it on and off, anywhere; it starts with the party's attack phase") {
	TurnMode t;
	CHECK_FALSE(t.on());
	CHECK(t.worldSeconds(0.02f) == doctest::Approx(0.02f)); // off: real time
	t.toggle();
	CHECK(t.on());
	CHECK(t.phase() == TurnPhase::PartyAttack);
	CHECK(t.worldSeconds(0.02f) == 0.f); // the world waits
	CHECK(t.toggle() == "Turn mode off");
	CHECK_FALSE(t.on());
}

TEST_CASE("turn mode: the party's attack phase, each able character once in party order, then its walk phase") {
	TurnMode t;
	t.toggle();
	const std::array<bool, TurnMode::MEMBERS> able = {true, false, true, true}; // Rūta unconscious
	CHECK(t.actor(able) == 0);
	CHECK(t.walk(1.f) == 0.f); // no walking in the attack phase
	t.acted(0);
	CHECK(t.done(0));
	CHECK_FALSE(t.done(1));
	CHECK(t.actor(able) == 2);
	t.acted(2);
	CHECK(t.actor(able) == 3);
	t.acted(3);
	CHECK(t.actor(able) == -1);
	CHECK(t.phase() == TurnPhase::PartyWalk);
	CHECK(t.stepsLeft() == TurnTuning::WALK_STEPS);
}

TEST_CASE("turn mode: the walk phase's steps, used up or ended early") {
	TurnMode t;
	t.toggle();
	CHECK(t.actor({}) == -1); // nobody able: straight to the walk
	REQUIRE(t.phase() == TurnPhase::PartyWalk);
	CHECK(t.walk(0.4f) == doctest::Approx(0.4f));
	CHECK(t.stepsLeft() == TurnTuning::WALK_STEPS); // 4.6 m: still 5 steps on the indicator
	CHECK(t.walk(1.f) == doctest::Approx(1.f));
	CHECK(t.stepsLeft() == TurnTuning::WALK_STEPS - 1);
	const float rest = t.walkLeft();
	CHECK(t.walk(10.f) == doctest::Approx(rest)); // no farther than allowed
	CHECK(t.phase() == TurnPhase::MonsterAttack);

	TurnMode early;
	early.toggle();
	early.actor({});
	early.walk(1.f);
	early.endWalk(); // B, an attack or a click
	CHECK(early.phase() == TurnPhase::MonsterAttack);
}

TEST_CASE("turn mode: the monsters' attack phase, one blow each apart, then their walk, then a new round") {
	TurnMode t;
	t.toggle();
	t.actor({});
	t.endWalk();
	CHECK(t.pass(0.1f) == -1); // waits for the game's list
	t.monstersStrike({4, 7});
	CHECK(t.pass(0.016f) == 4);
	CHECK(t.pass(0.3f) == -1);
	CHECK(t.pass(TurnTuning::BLOW_SECONDS) == 7);
	CHECK(t.worldSeconds(0.02f) == 0.f); // the blows: the world still
	CHECK(t.pass(TurnTuning::BLOW_SECONDS) == -1); // the last blow's pause
	CHECK(t.phase() == TurnPhase::MonsterWalk);
	CHECK(t.worldSeconds(0.02f) == doctest::Approx(0.02f)); // the monsters walk
	CHECK(t.worldSeconds(5.f) == doctest::Approx(TurnTuning::MONSTER_WALK_SECONDS)); // no longer than the phase
	t.pass(TurnTuning::MONSTER_WALK_SECONDS);
	CHECK(t.phase() == TurnPhase::PartyAttack); // a new round: everyone acts again
	CHECK(t.actor(ALL) == 0);

	TurnMode none; // no monster in reach: straight to the walk
	none.toggle();
	none.actor({});
	none.endWalk();
	none.monstersStrike({});
	CHECK(none.pass(0.016f) == -1);
	CHECK(none.phase() == TurnPhase::MonsterWalk);
}

TEST_CASE("exploration-topics: an attack or a spell goes ahead off and in the party's attack phase, ends its walk") {
	TurnMode t;
	CHECK(t.tryAction().allowed); // off
	t.toggle();
	const TurnMode::Action attack = t.tryAction();
	CHECK(attack.allowed);
	CHECK(attack.message.empty());
	for (int i = 0; i < TurnMode::MEMBERS; i++)
		t.acted(i);
	CHECK(t.actor(ALL) == -1);
	REQUIRE(t.phase() == TurnPhase::PartyWalk);
	const TurnMode::Action walk = t.tryAction();
	CHECK_FALSE(walk.allowed);
	CHECK(walk.message == "The walk ends: the monsters' turn");
	REQUIRE(t.phase() == TurnPhase::MonsterAttack);
	const TurnMode::Action monsters = t.tryAction();
	CHECK_FALSE(monsters.allowed);
	CHECK(monsters.message.empty());
	CHECK(t.phase() == TurnPhase::MonsterAttack);
}

TEST_CASE("exploration-topics: the banner names the phase, who acts and the walk's steps left") {
	TurnMode t;
	t.toggle();
	CHECK(t.banner("Egle") == "Turn mode: Egle acts (B: pass)");
	CHECK(t.banner("") == "Turn mode: the party acts");
	for (int i = 0; i < TurnMode::MEMBERS; i++)
		t.acted(i);
	CHECK(t.actor(ALL) == -1);
	CHECK(t.banner("") == "Turn mode: the party walks, 5 steps left (B: end)");
	t.walk(4.f * TurnTuning::STEP_METRES);
	CHECK(t.banner("") == "Turn mode: the party walks, 1 step left (B: end)");
	t.endWalk();
	CHECK(t.banner("") == "Turn mode: the monsters attack");
	t.monstersStrike({});
	static_cast<void>(t.pass(TurnTuning::BLOW_SECONDS));
	CHECK(t.banner("") == "Turn mode: the monsters move");
}
