#ifndef CALENDAR_H
#define CALENDAR_H

#include "game_time.h"
#include "tables_fwd.h"
#include <cstdint>
#include <string>
#include <vector>

// The calendar (plan calendar, design.md Time): the game clock's days as dates, the seasons, the sun's path over the
// year, and the two ways a party tells the time. Every party knows the rough time (the month and its part, the part
// of the day); the knowledge calendar (knowledge.tsv) gives the exact one (the day, the month, the year, hh:mm).
// The real months and their lengths, no leap years; their names: months.tsv (Lithuanian month names in English).
// The weekdays (plan weekdays): seven in an unbroken row over months and years, their names weekdays.tsv.
// GL-free; tests/unit/calendar_test.cpp.

constexpr int MONTHS = 12;
constexpr int DAYS_PER_YEAR = 365;
constexpr int WEEKDAYS = 7;
constexpr int MONTH_DAYS[MONTHS] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
// A new game's day 1: late spring of 1250 ("Late, Of Cuckoos").
constexpr int START_YEAR = 1250, START_MONTH = 5, START_DAY = 25;
// Day 1's weekday, 0 Monday: a Wednesday, as 25 May 1250 was in the real (Julian) year.
constexpr int START_WEEKDAY = 2;
// Where the sun is reckoned: about the Baltic lands' latitude.
constexpr float LATITUDE_DEG = 55.f;

struct Date {
	int day = 1; // of the month, 1 on
	int month = 1; // 1 January to 12 December
	int year = START_YEAR;
	[[nodiscard]] bool operator==(const Date&) const = default;
};

// The date of the clock's day (GameTime::day: 1 the start, 0 and below before it).
[[nodiscard]] Date dateOf(int gameDay);
// Its day on the clock: dateOf the other way.
[[nodiscard]] int gameDayOf(const Date& date);
// A real day of the calendar's: its month 1 to 12, its day within the month's length.
[[nodiscard]] bool validDate(const Date& date);
// 0 for 1 January to 364 for 31 December.
[[nodiscard]] int dayOfYear(const Date& date);
[[nodiscard]] int dayOfYear(int gameDay);

// The weekday of the clock's day, 0 (First Day) to 6, the days before day 1 too.
[[nodiscard]] int weekdayOf(int gameDay);

// --- Parts of the month, the day, the year ---

enum class MonthPart : std::uint8_t { Early, Middle, Late };
// Days 1 to 10 early, 11 to 20 middle, the rest late.
[[nodiscard]] MonthPart monthPart(int dayOfMonth);
[[nodiscard]] const char* monthPartName(MonthPart part); // "Early"

enum class DayPart : std::uint8_t { Dawn, Morning, Noon, Evening, Dusk, Night };
// Dawn: DAWN_HALF either side of sunrise; dusk the same round sunset; noon NOON_HALF either side of the sun's
// highest; morning and evening between; night the rest.
constexpr double DAWN_HALF = 45.0, NOON_HALF = 60.0;
[[nodiscard]] DayPart dayPart(int dayOfYear, double minuteOfDay);
[[nodiscard]] const char* dayPartName(DayPart part); // "dawn"

enum class Season : std::uint8_t { Spring, Summer, Autumn, Winter };
// Spring March to May, summer June to August, autumn September to November, winter December to February.
[[nodiscard]] Season seasonOf(int month);
[[nodiscard]] const char* seasonName(Season season); // "Spring"

// --- The sun over the year ---

// The sun's highest in minutes after midnight: 12:20 at midwinter, 13:20 at midsummer, a smooth turn between (the
// user's clock: up about 4:45 to 22:00 at midsummer, 8:40 to 16:00 at midwinter).
[[nodiscard]] double solarNoon(int dayOfYear);
// The sun's top edge on the horizon, minutes after midnight. Never a polar day or night at this latitude.
[[nodiscard]] double sunrise(int dayOfYear);
[[nodiscard]] double sunset(int dayOfYear);
// Its height over the horizon in degrees (below 0 at night) and its compass bearing (0 north, 90 east).
[[nodiscard]] float sunElevation(int dayOfYear, double minuteOfDay);
[[nodiscard]] float sunAzimuth(int dayOfYear, double minuteOfDay);

// --- The sundial (the party bar's, plan calendar) ---

// A horizontal dial at LATITUDE_DEG, its style pointing north: the hour line of a time `hoursFromNoon` (solar, the
// sun's highest 0) in degrees from the noon line, clockwise seen from above (the afternoon's east, above 0):
// tan = sin(latitude) tan(hour angle), on round past six hours.
[[nodiscard]] float hourLineDeg(double hoursFromNoon);
// The style's shadow: none with the sun down; its bearing on the dial (hourLineDeg of the time) and its length, a
// share of the dial's radius: short with the sun high, reaching the rim with it low.
struct SundialShadow {
	bool cast = false;
	float angleDeg = 0.f;
	float length = 0.f;
};
[[nodiscard]] SundialShadow sundialShadow(int dayOfYear, double minuteOfDay);

// --- The time as told ---

// "Late, Of Cuckoos": the rough date every party knows.
[[nodiscard]] std::string roughDate(const std::vector<MonthRow>& months, const Date& date);
// "Third Day, 25 Of Cuckoos 1250": the exact one (the knowledge calendar).
[[nodiscard]] std::string
exactDate(const std::vector<MonthRow>& months, const std::vector<WeekdayRow>& weekdays, const Date& date);
// The clock told: "Late, Of Cuckoos, evening" roughly; "Third Day, 25 Of Cuckoos 1250, 17:42" exactly.
[[nodiscard]] std::string timeText(
	const std::vector<MonthRow>& months,
	const std::vector<WeekdayRow>& weekdays,
	const GameTime& time,
	bool exact
);

// The clock's minutes (GameTime::minutes) when the next dawn begins (DAWN_HALF before sunrise), after `minutes`.
[[nodiscard]] double nextDawn(double minutes);

#endif
