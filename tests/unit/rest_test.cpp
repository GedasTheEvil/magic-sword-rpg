// Rest and wait (plan calendar, design.md Time): a rest heals every character not dead and eats a meal each, refused
// without the food or with an enemy near; a wait costs nothing; the wait buttons only with calendar; the rest screen's
// layout; a run on the clock (the solved scenarios' checks).
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/rules/rest.h"
#include "../../src/world/rule_names.h"
#include <algorithm>
#include <cmath>

namespace {

void set(Character& c, Condition condition) { c.conditions.set(static_cast<size_t>(condition)); }
bool has(const Character& c, Condition condition) { return c.conditions.test(static_cast<size_t>(condition)); }

// Four hurt characters: full at 30 health and 10 mana.
Party hurtParty() {
	Party p;
	for (Character& c : p.members) {
		c.healthMax = 30;
		c.health = 5;
		c.manaMax = 10;
		c.mana = 1;
	}
	return p;
}

} // namespace

TEST_CASE("calendar: a new party has food for a few rests") {
	const Party p;
	CHECK(p.food == START_FOOD);
	CHECK(p.food / restFood(p) >= 3);
}

TEST_CASE("calendar: a rest eats a meal for each character awake to eat, then heals them all") {
	Party p = hurtParty();
	set(p.members[1], Condition::Weak);
	set(p.members[1], Condition::Poisoned);
	p.members[2].health = 0;
	set(p.members[2], Condition::Unconscious);
	set(p.members[3], Condition::Dead);
	p.members[3].health = -50;
	CHECK(restFood(p) == 3); // the dead does not eat
	REQUIRE(canRest(p, false) == RestCheck::Ok);
	eatForRest(p);
	CHECK(p.food == START_FOOD - 3);
	rested(p);
	for (int i = 0; i < 3; i++) {
		CHECK(p.members[static_cast<size_t>(i)].health == 30);
		CHECK(p.members[static_cast<size_t>(i)].mana == 10);
	}
	CHECK_FALSE(has(p.members[1], Condition::Weak));
	CHECK(has(p.members[1], Condition::Poisoned)); // its cure is not sleep
	CHECK_FALSE(has(p.members[2], Condition::Unconscious));
	CHECK(p.members[3].health == -50);
	CHECK(has(p.members[3], Condition::Dead));
}

TEST_CASE("calendar: no rest without the food or with an enemy near; a wait needs only the peace") {
	Party p = hurtParty();
	p.food = 3;
	CHECK(canRest(p, false) == RestCheck::Food);
	CHECK(restRefusal(RestCheck::Food) == "Not enough food.");
	p.food = 4;
	CHECK(canRest(p, false) == RestCheck::Ok);
	CHECK(canRest(p, true) == RestCheck::Enemies);
	CHECK(restRefusal(RestCheck::Enemies) == "There are enemies nearby.");
	p.food = 0;
	CHECK(canWait(false) == RestCheck::Ok);
	CHECK(canWait(true) == RestCheck::Enemies);
	CHECK(restRefusal(RestCheck::Ok).empty());
}

TEST_CASE("calendar: the wait buttons only with the calendar") {
	CHECK(restButtons(false) == std::vector{RestButton::Rest, RestButton::Leave});
	const std::vector<RestButton> all = restButtons(true);
	CHECK(std::ranges::find(all, RestButton::WaitHour) != all.end());
	CHECK(std::ranges::find(all, RestButton::WaitDawn) != all.end());
	CHECK(std::string(restButtonName(RestButton::WaitDawn)) == "Wait until dawn");
}

TEST_CASE("calendar: the rest screen's layout: the sky square, the text right of it, the tiles across under both") {
	for (const int n : {2, 4}) {
		const ui::RestLayout l = ui::restLayout(n);
		CAPTURE(n);
		CHECK(l.sky.w == doctest::Approx(l.sky.h));
		CHECK(l.sky.within(l.page));
		CHECK(l.text.within(l.page));
		CHECK_FALSE(l.sky.overlaps(l.text));
		CHECK(l.band.y > l.text.y + l.text.h);
		REQUIRE(l.options.size() == static_cast<size_t>(n));
		for (size_t i = 0; i < l.options.size(); i++) {
			CHECK(l.options[i].within(l.page));
			CHECK(l.options[i].y + l.options[i].h < l.sky.y);
			if (i > 0)
				CHECK_FALSE(l.options[i].overlaps(l.options[i - 1]));
		}
	}
}

// The parked scenarios' checks (tests/scenarios/solved/calendar*.txt): a run on the clock.
TEST_CASE("calendar: a rest from 20:00 runs 8 hours to 4:00 the next day, eats its meals once, then heals") {
	Party p = hurtParty();
	p.food = 5;
	GameTime t;
	t.setClock(20 * 60);
	RestRun run;
	REQUIRE(run.start(RestButton::Rest, p, t.minutes, false) == RestCheck::Ok);
	CHECK(p.food == 1);
	CHECK(run.running());
	CHECK_FALSE(run.pass(60.0, t.minutes, p)); // part of the way: not healed yet
	CHECK(p.members[0].health == 5);
	CHECK(run.pass(1000.0, t.minutes, p)); // no further than its 8 hours
	CHECK_FALSE(run.running());
	CHECK(t.day() == 2);
	CHECK(t.minuteOfDay() == doctest::Approx(4 * 60));
	CHECK(p.members[0].health == 30);
	// Too little food for the next: refused, nothing passes.
	CHECK(run.start(RestButton::Rest, p, t.minutes, false) == RestCheck::Food);
	CHECK_FALSE(run.running());
	CHECK(p.food == 1);
}

TEST_CASE("calendar: a wait costs no food: an hour, or until the next dawn") {
	Party p;
	GameTime t;
	t.setClock(20 * 60);
	RestRun run;
	REQUIRE(run.start(RestButton::WaitHour, p, t.minutes, false) == RestCheck::Ok);
	CHECK(run.pass(1000.0, t.minutes, p));
	CHECK(t.minuteOfDay() == doctest::Approx(21 * 60));
	REQUIRE(run.start(RestButton::WaitDawn, p, t.minutes, false) == RestCheck::Ok);
	CHECK(run.pass(10000.0, t.minutes, p));
	CHECK(t.day() == 2);
	CHECK(dayPart(dayOfYear(t.day()), t.minuteOfDay() + 1) == DayPart::Dawn);
	CHECK(p.food == START_FOOD);
}

TEST_CASE("calendar: with an enemy near neither a rest nor a wait starts; the clock and the food stay") {
	Party p;
	RestRun run;
	double clock = 20 * 60;
	for (const RestButton b : {RestButton::Rest, RestButton::WaitHour, RestButton::WaitDawn})
		CHECK(run.start(b, p, clock, true) == RestCheck::Enemies);
	CHECK_FALSE(run.running());
	CHECK_FALSE(run.pass(100.0, clock, p));
	CHECK(clock == 20 * 60);
	CHECK(p.food == START_FOOD);
}

TEST_CASE("tavern-bed: a night is 8 hours, or on until dawn when the party goes to bed in the evening") {
	const auto at = [](int hour) { return bedMinutes(hour * 60.0); };
	const auto wakes = [&](int hour) { return std::fmod(hour * 60.0 + at(hour), 24 * 60.0); };
	CHECK(at(12) == doctest::Approx(8 * 60)); // a nap at noon
	CHECK(at(2) == doctest::Approx(8 * 60)); // dawn too near
	CHECK(wakes(19) == doctest::Approx(wakes(20))); // both at dawn
	CHECK(at(20) > 8 * 60);
	for (int h = 0; h < 24; h++) {
		CAPTURE(h);
		CHECK(at(h) >= 8 * 60);
		CHECK(at(h) <= 12 * 60);
	}
}
