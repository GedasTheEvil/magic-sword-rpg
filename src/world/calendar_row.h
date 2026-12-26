#ifndef CALENDAR_ROW_H
#define CALENDAR_ROW_H

#include <string>

// The rows of the months, the weekdays and the factions (tables.h loads them).

// --- The months (plan calendar) ---

// A month of the calendar (world/calendar.h: their lengths), in the year's order: its Lithuanian name and the game's
// ("Of Cuckoos": the Lithuanian name in English). Exactly MONTHS rows.
struct MonthRow {
	std::string id; // the English month: "may"
	std::string lithuanian; // "Gegužė"
	std::string name; // "Of Cuckoos"
	int line = 0;
};

// --- The weekdays (plan weekdays) ---

// A day of the week, Monday first: its Lithuanian name and the game's ("Third Day"). Exactly WEEKDAYS rows.
struct WeekdayRow {
	std::string id; // the English day: "monday"
	std::string lithuanian; // "Pirmadienis"
	std::string name; // "First Day"
	int line = 0;
};

// --- Factions (plan reputation, design.md Reputation) ---

// Whom a region belongs to (its `faction` line): the party has a reputation with each (src/rules/reputation.h).
struct FactionRow {
	std::string id; // "baltic"
	std::string name; // "the Balts"
	int line = 0;
};

#endif
