// Rest and wait (plan calendar, design.md Time): a rest heals every character not dead and eats food by the place (plan
// food-as-days: 1, 2 hostile, 3 indoors; a cook's less), refused without the food or with an enemy near; a wait costs
// nothing; the wait buttons only with calendar; the rest screen's layout; a run on the clock (the solved scenarios'
// checks).
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/paths.h"
#include "../../src/rules/rest.h"
#include "../../src/world/region.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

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
	CHECK(p.food == 5);
	CHECK(p.food >= restFood(p, RestPlace::Indoor)); // a dungeon's rest too
}

TEST_CASE("calendar: a rest eats the place's food, whoever is awake to eat, then heals them all") {
	Party p = hurtParty();
	set(p.members[1], Condition::Weak);
	set(p.members[1], Condition::Poisoned);
	p.members[2].health = 0;
	set(p.members[2], Condition::Unconscious);
	set(p.members[3], Condition::Dead);
	p.members[3].health = -50;
	CHECK(restFood(p, RestPlace::Normal) == 1); // the number does not depend on who eats
	REQUIRE(canRest(p, RestPlace::Normal, false) == RestCheck::Ok);
	eatForRest(p, RestPlace::Normal);
	CHECK(p.food == START_FOOD - 1);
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

TEST_CASE("travel-training-heal: the nights give health and mana as a rest does, and the road takes only weak") {
	Party p = hurtParty();
	set(p.members[0], Condition::Weak);
	set(p.members[0], Condition::Afraid);
	set(p.members[0], Condition::Paralysed);
	set(p.members[1], Condition::Diseased);
	p.members[2].health = 45; // above the maximum: not cut
	set(p.members[3], Condition::Stoned);
	restOnTheWay(p);
	CHECK(p.members[0].health == 30);
	CHECK_FALSE(has(p.members[0], Condition::Weak));
	CHECK(has(p.members[0], Condition::Afraid));
	CHECK(has(p.members[0], Condition::Paralysed));
	CHECK(p.members[1].health == hurtParty().members[1].health);
	CHECK(p.members[1].mana == 10);
	CHECK(p.members[2].health == 45);
	CHECK(p.members[3].mana == 1);
}

TEST_CASE("food-as-days: a rest eats 1 in a normal region, 2 in a hostile one, 3 indoors; a cook 1 less, never 0") {
	Party p;
	CHECK(restFood(p, RestPlace::Normal) == 1);
	CHECK(restFood(p, RestPlace::Hostile) == 2);
	CHECK(restFood(p, RestPlace::Indoor) == 3);
	p.help.meals = 1; // a cook's (hirelings.h)
	CHECK(restFood(p, RestPlace::Normal) == 1);
	CHECK(restFood(p, RestPlace::Hostile) == 1);
	CHECK(restFood(p, RestPlace::Indoor) == 2);
}

TEST_CASE("food-as-days: each place's rest eats its food, and is refused with less") {
	for (const RestPlace place : {RestPlace::Normal, RestPlace::Hostile, RestPlace::Indoor})
		for (const int cook : {0, 1}) {
			Party p;
			p.help.meals = cook;
			const int food = restFood(p, place);
			CAPTURE(food);
			p.food = 7;
			RestRun run;
			REQUIRE(run.start(RestButton::Rest, p, place, 0.0, false) == RestCheck::Ok);
			CHECK(p.food == 7 - food);
			p.food = food - 1;
			CHECK(canRest(p, place, false) == RestCheck::Food);
		}
	Party p;
	p.food = 2;
	CHECK(canRest(p, RestPlace::Indoor, false) == RestCheck::Food); // a dungeon's rest at 2
}

TEST_CASE("food-as-days: the place is the map's: indoors, or a region's hostile line until its quest is done") {
	const auto notDone = [](const std::string&) { return false; };
	const auto done = [](const std::string& quest) { return quest == "cleared"; };
	MapErrors errors("m");
	MapHeader normal, hostile, until;
	for (const MapLine& line : splitMapLines("hostile"))
		CHECK(readHeaderLine(line, "region", hostile, errors));
	for (const MapLine& line : splitMapLines("hostile until cleared"))
		CHECK(readHeaderLine(line, "region", until, errors));
	CHECK(errors.empty());
	CHECK(restPlace(normal, false, notDone) == RestPlace::Normal);
	CHECK(restPlace(normal, true, notDone) == RestPlace::Indoor);
	CHECK(restPlace(hostile, false, done) == RestPlace::Hostile);
	CHECK(restPlace(until, false, notDone) == RestPlace::Hostile);
	CHECK(restPlace(until, false, done) == RestPlace::Normal);
}

TEST_CASE("food-as-days: a hostile line indoors, twice or misspelt is a map error") {
	for (const char* text : {"hostile", "hostile until", "hostile since q"}) {
		CAPTURE(text);
		MapErrors errors("m");
		MapHeader header;
		const bool indoors = std::string(text) == "hostile";
		for (const MapLine& line : splitMapLines(text))
			CHECK(readHeaderLine(line, indoors ? "indoor" : "region", header, errors));
		CHECK(errors.all().size() == 1);
	}
	MapErrors errors("m");
	MapHeader header;
	for (const MapLine& line : splitMapLines("hostile\nhostile"))
		CHECK(readHeaderLine(line, "region", header, errors));
	CHECK(errors.all().size() == 1);
}

TEST_CASE("food-as-days: of the shipped regions Vilkakalnis alone is hostile") {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables);
	int hostile = 0;
	for (const auto& entry : std::filesystem::directory_iterator(CONTENT_DIR "maps/regions")) {
		const std::optional<Region> region = loadRegion(entry.path().string(), *tables, errors);
		CAPTURE(entry.path().string());
		REQUIRE(region);
		const bool is = region->text.header.hostile.line != 0;
		CHECK(is == (entry.path().filename() == "vilkakalnis"));
		hostile += is ? 1 : 0;
	}
	CHECK(hostile == 1);
}

TEST_CASE("calendar: no rest without the food or with an enemy near; a wait needs only the peace") {
	Party p = hurtParty();
	p.food = 1;
	CHECK(canRest(p, RestPlace::Hostile, false) == RestCheck::Food);
	CHECK(restRefusal(RestCheck::Food) == "Not enough food.");
	p.food = 2;
	CHECK(canRest(p, RestPlace::Hostile, false) == RestCheck::Ok);
	CHECK(canRest(p, RestPlace::Hostile, true) == RestCheck::Enemies);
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

// Plan calendar: a run on the clock.
TEST_CASE("calendar: a rest from 20:00 runs 8 hours to 4:00 the next day, eats its food once, then heals") {
	Party p = hurtParty();
	p.food = 3;
	GameTime t;
	t.setClock(20 * 60);
	RestRun run;
	REQUIRE(run.start(RestButton::Rest, p, RestPlace::Hostile, t.minutes, false) == RestCheck::Ok);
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
	CHECK(run.start(RestButton::Rest, p, RestPlace::Hostile, t.minutes, false) == RestCheck::Food);
	CHECK_FALSE(run.running());
	CHECK(p.food == 1);
}

TEST_CASE("calendar: a wait costs no food: an hour, or until the next dawn") {
	Party p;
	GameTime t;
	t.setClock(20 * 60);
	RestRun run;
	REQUIRE(run.start(RestButton::WaitHour, p, RestPlace::Normal, t.minutes, false) == RestCheck::Ok);
	CHECK(run.pass(1000.0, t.minutes, p));
	CHECK(t.minuteOfDay() == doctest::Approx(21 * 60));
	REQUIRE(run.start(RestButton::WaitDawn, p, RestPlace::Normal, t.minutes, false) == RestCheck::Ok);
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
		CHECK(run.start(b, p, RestPlace::Normal, clock, true) == RestCheck::Enemies);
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
