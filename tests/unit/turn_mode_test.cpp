// Turn mode (plan turn-mode): the order characters and monsters act in, on and off by Enter and by the monsters
// near, when the world runs and when it waits for a character, a step's length and who it charges.
#include "../../external/doctest/doctest.h"
#include "../../src/rules/turn_mode.h"
#include <vector>

TEST_CASE("turn mode: the order is the recoveries' end, a character first on a tie") {
	const std::vector<TurnActor> order = turnOrder({
		{.member = 0, .ready = 1.2f},
		{.monster = 3, .ready = 0.5f},
		{.member = 2, .ready = 0.f},
		{.monster = 1, .ready = 0.f},
		{.member = 1, .ready = 0.5f},
		{.monster = 0, .ready = 0.5f},
	});
	const std::vector<TurnActor> want = {
		{.member = 2, .ready = 0.f},
		{.monster = 1, .ready = 0.f},
		{.member = 1, .ready = 0.5f},
		{.monster = 0, .ready = 0.5f},
		{.monster = 3, .ready = 0.5f},
		{.member = 0, .ready = 1.2f},
	};
	CHECK(order == want);
}

TEST_CASE("turn mode: Enter switches it on only with a monster near; none near switches it off") {
	TurnMode t;
	CHECK(t.toggle(false) == "No monster near: no turn mode");
	CHECK_FALSE(t.on());
	t.toggle(true);
	CHECK(t.on());
	CHECK_FALSE(t.keep(true));
	CHECK(t.on());
	CHECK(t.keep(false)); // the last one died or was left behind
	CHECK_FALSE(t.on());
	CHECK_FALSE(t.keep(false)); // only once
	t.toggle(true);
	CHECK(t.toggle(true) == "Turn mode off");
	CHECK_FALSE(t.on());
}

TEST_CASE("turn mode: the world waits for a ready character, runs while all recover, a missile flies or a step") {
	TurnMode t;
	CHECK(t.worldSeconds(0.02f, true, false) == doctest::Approx(0.02f)); // off: real time
	t.toggle(true);
	CHECK(t.worldSeconds(0.02f, true, false) == 0.f); // a character's turn
	CHECK(t.worldSeconds(0.02f, false, false) == doctest::Approx(0.02f)); // all recovering: the monsters' turns
	CHECK(t.worldSeconds(0.02f, true, true) == doctest::Approx(0.02f)); // the arrow lands first

	t.step(2);
	CHECK(t.stepping());
	CHECK(t.worldSeconds(0.1f, true, false) == doctest::Approx(0.1f));
	int ended = -1;
	float walked = 0.f;
	for (int frame = 0; frame < 100 && ended < 0; frame++) {
		ended = t.pass(0.125f); // exact in binary: 4 frames
		walked += 0.125f;
	}
	CHECK(ended == 2); // its recovery starts
	CHECK(walked == doctest::Approx(TurnTuning::STEP_SECONDS));
	CHECK_FALSE(t.stepping());
	CHECK(t.pass(0.1f) == -1);
	CHECK(t.worldSeconds(0.02f, true, false) == 0.f); // the next one's turn

	t.step(1); // a step cut short by the mode's end charges no one
	t.toggle(true);
	CHECK_FALSE(t.stepping());
	CHECK(t.pass(1.f) == -1);
}
