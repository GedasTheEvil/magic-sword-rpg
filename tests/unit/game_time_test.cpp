// The game clock (plan time-of-day): a minute a real second, minutes to the day and hh:mm, a frame's cap, travel's
// days, the hour set; "HH:MM" parsed.
#include "../../external/doctest/doctest.h"
#include "../../src/world/game_time.h"

TEST_CASE("time-of-day: a new game starts on day 1 at 9:00; minutes to the day and hh:mm") {
	GameTime t;
	CHECK(t.day() == 1);
	CHECK(t.clockText() == "09:00");
	t.minutes = MINUTES_PER_DAY - 1;
	CHECK(t.day() == 1);
	CHECK(t.clockText() == "23:59");
	t.minutes = MINUTES_PER_DAY;
	CHECK(t.day() == 2);
	CHECK(t.clockText() == "00:00");
	t.minutes = 2.0 * MINUTES_PER_DAY + 17 * 60 + 5.7; // a part of a minute shows as the whole one before
	CHECK(t.day() == 3);
	CHECK(t.hour() == 17);
	CHECK(t.minute() == 5);
	CHECK(t.clockText() == "17:05");
	CHECK(t.minuteOfDay() == doctest::Approx(17 * 60 + 5.7));
}

TEST_CASE("time-of-day: a real second is a game minute; a long frame passes no more than its cap; travel adds days") {
	GameTime t;
	t.setClock(10 * 60);
	for (int i = 0; i < 60; i++)
		t.pass(1.f / 60.f);
	CHECK(t.minuteOfDay() == doctest::Approx(10 * 60 + 1));
	t.pass(5.f); // a map's loading: not five minutes
	CHECK(t.minuteOfDay() == doctest::Approx(10 * 60 + 1 + MAX_FRAME_SECONDS));
	t.pass(-1.f);
	CHECK(t.minuteOfDay() == doctest::Approx(10 * 60 + 1 + MAX_FRAME_SECONDS));
	t.passDays(2);
	CHECK(t.day() == 3);
	CHECK(t.hour() == 10);
	t.setClock(5 * 60 + 45); // the same day
	CHECK(t.day() == 3);
	CHECK(t.clockText() == "05:45");
	// A whole day is 24 real minutes.
	GameTime d;
	d.setClock(0);
	for (int i = 0; i < 24 * 60 * 4; i++)
		d.pass(0.25f);
	CHECK(d.day() == 2);
	CHECK(d.clockText() == "00:00");
}

TEST_CASE("time-of-day: HH:MM parsed, 00:00 to 23:59") {
	CHECK(parseClock("17:30") == 17 * 60 + 30);
	CHECK(parseClock("5:45") == 5 * 60 + 45);
	CHECK(parseClock("00:00") == 0);
	CHECK(parseClock("23:59") == 23 * 60 + 59);
	for (const char* bad : {"24:00", "12:60", "12", "12:5", ":30", "a:bc", "12:30x", "-1:30", "123:00", ""})
		CHECK_FALSE(parseClock(bad).has_value());
}
