#ifndef MONSTER_HOURS_H
#define MONSTER_HOURS_H

#include "calendar.h"
#include "monster_row.h"
#include "tsv.h"

// A monster by the time of day (plan monster-time-of-day, design.md Monsters): stronger or weaker at the hours its row
// names (monsters.tsv `stronger`, `weaker`), by monster_hours.tsv's percents. Read from the game's clock when it
// attacks or sees, never saved. GL-free; tests/unit/monster_hours_test.cpp.

// The time as the monsters of a map feel it.
struct MonsterHour {
	DayPart part = DayPart::Morning;
	bool openSky = true; // outdoors: the daylight reaches them
};
// The clock's minutes (GameTime::minutes) on a map.
[[nodiscard]] MonsterHour monsterHour(double minutes, bool openSky);

// Whether these hours are now: `night` and `day` (the sun up) by the clock, indoors too; `dusk` dawn as well;
// `daylight` the day under the open sky.
[[nodiscard]] bool isNow(HourOf when, const MonsterHour& hour);

// What the hour changes of a row; the row's own numbers at any other.
struct MonsterStrength {
	float senses = 1.f; // the share of its row's `sight`, and `rise`, it notices the party within
	int attack = 0;
	Dice damage, shot;
};
[[nodiscard]] MonsterStrength strengthAt(const MonsterRow& row, const MonsterHour& hour);

// "at night", "in daylight": as the monster info box says it.
[[nodiscard]] const char* hoursText(HourOf when);

#endif
