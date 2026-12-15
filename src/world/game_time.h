#ifndef GAME_TIME_H
#define GAME_TIME_H

#include "../core/timer.h" // parseClock
#include <string>

// The game's clock (plan time-of-day, design.md Time): minutes since day 1's midnight. One game minute passes per real
// second (MM's: a day lasts 24 real minutes), on the game's frame time (core/timer.h: the virtual clock in scenarios),
// only while the world runs (a screen open holds it). Travel adds its days. GL-free; tests/unit/game_time_test.cpp.

constexpr int MINUTES_PER_DAY = 24 * 60;
constexpr float GAME_MINUTES_PER_REAL_SECOND = 1.f;
constexpr int START_MINUTE = 9 * 60; // a new game: day 1, 9:00
// Scenario runs and --shot start here unless they say `time`: the fixed day's sun (fairDay, daylight.h), so their
// pictures stay as they were before the clock.
constexpr int FAIR_MINUTE = 14 * 60 + 20;
// A frame that took longer (a map's loading) passes only this much time.
constexpr float MAX_FRAME_SECONDS = 0.25f;

struct GameTime {
	double minutes = START_MINUTE;

	// `seconds` of real time pass (at most MAX_FRAME_SECONDS of it).
	void pass(float seconds);
	void passDays(int days) { minutes += static_cast<double>(days) * MINUTES_PER_DAY; }
	// Day 1 is the first.
	[[nodiscard]] int day() const;
	// Minutes since the day's midnight, 0 to MINUTES_PER_DAY (not reached).
	[[nodiscard]] double minuteOfDay() const;
	[[nodiscard]] int hour() const;
	[[nodiscard]] int minute() const;
	// "09:05".
	[[nodiscard]] std::string clockText() const;
	// The same day, at `minuteOfDay`.
	void setClock(int minuteOfDay);
};

#endif
