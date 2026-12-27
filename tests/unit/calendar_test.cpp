// The calendar (plan calendar, design.md Time): the clock's days as dates (the month lengths, the year's turn), the
// month's and the day's parts at their bounds, the seasons, sunrise and sunset over the year at 55 degrees north, the
// next dawn, the time told roughly and exactly; the months table.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/calendar.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/calendar_row.h"
#include "../../src/world/tables.h"
#include <string>
#include <vector>

namespace {

constexpr int MIDSUMMER = 171, MIDWINTER = 354; // 21 June, 21 December

const std::vector<MonthRow>& months() {
	static const std::vector<MonthRow> m = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		const std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return t->months;
	}();
	return m;
}

const std::vector<WeekdayRow>& weekdays() {
	static const std::vector<WeekdayRow> w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		const std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return t->weekdays;
	}();
	return w;
}

// "04:45" from minutes after midnight.
std::string hhmm(double minutes) {
	GameTime t;
	t.minutes = minutes;
	return t.clockText();
}

} // namespace

TEST_CASE("calendar: day 1 is 25 May 1250; the days count on through the months and the year's turn") {
	CHECK(dateOf(1) == Date{25, 5, 1250});
	CHECK(dateOf(7) == Date{31, 5, 1250});
	CHECK(dateOf(8) == Date{1, 6, 1250});
	CHECK(dateOf(1 + 365) == Date{25, 5, 1251});
	const int newYear = gameDayOf(Date{1, 1, 1251});
	CHECK(dateOf(newYear - 1) == Date{31, 12, 1250});
	CHECK(dateOf(newYear) == Date{1, 1, 1251});
	CHECK(dateOf(gameDayOf(Date{28, 2, 1251}) + 1) == Date{1, 3, 1251}); // no leap years
	CHECK(dateOf(0) == Date{24, 5, 1250}); // before the start: a script's earlier date
	CHECK(dateOf(-143) == Date{1, 1, 1250});
	CHECK(dateOf(-144) == Date{31, 12, 1249});
	for (int day = -400; day < 800; day += 37)
		CHECK(gameDayOf(dateOf(day)) == day);
	CHECK(dayOfYear(Date{1, 1, 1250}) == 0);
	CHECK(dayOfYear(Date{31, 12, 1250}) == 364);
	CHECK(validDate(Date{28, 2, 1250}));
	CHECK_FALSE(validDate(Date{29, 2, 1250}));
	CHECK_FALSE(validDate(Date{31, 4, 1250}));
	CHECK_FALSE(validDate(Date{1, 13, 1250}));
}

TEST_CASE("weekdays: day 1 is a Third Day; an unbroken row over months, years and the days before day 1") {
	// plan weekdays
	CHECK(weekdayOf(1) == 2); // Wednesday, 25 May 1250
	CHECK(weekdayOf(8) == weekdayOf(1));
	CHECK(weekdayOf(5) == 6);
	CHECK(weekdayOf(6) == 0);
	CHECK(weekdayOf(8) == (weekdayOf(7) + 1) % WEEKDAYS); // May into June
	const int newYear = gameDayOf(Date{1, 1, 1251});
	CHECK(weekdayOf(newYear) == (weekdayOf(newYear - 1) + 1) % WEEKDAYS);
	CHECK(weekdayOf(1 + 365) == 3); // a year of 52 weeks and a day
	CHECK(weekdayOf(0) == 1);
	CHECK(weekdayOf(-1) == 0);
	CHECK(weekdayOf(-2) == 6);
	for (int day = -400; day < 400; day++)
		CHECK(weekdayOf(day + 1) == (weekdayOf(day) + 1) % WEEKDAYS);
}

TEST_CASE("weekdays: the exact date begins with the weekday, the rough one has none") { // plan weekdays
	GameTime t;
	t.minutes = 24 * 60 + 9 * 60; // day 2
	CHECK(exactDate(months(), weekdays(), dateOf(2)) == "Fourth Day, 26 Of Cuckoos 1250");
	CHECK(timeText(months(), weekdays(), t, true) == "Fourth Day, 26 Of Cuckoos 1250, 09:00");
	CHECK(timeText(months(), weekdays(), t, false).find("Day") == std::string::npos);
}

TEST_CASE("weekdays: the table: seven, Monday first, in order") { // plan weekdays
	REQUIRE(weekdays().size() == WEEKDAYS);
	CHECK(weekdays()[0].id == "monday");
	CHECK(weekdays()[0].name == "First Day");
	CHECK(weekdays()[2].lithuanian == "Trečiadienis");
	CHECK(weekdays()[6].name == "Seventh Day");
	MapErrors wrong("weekdays.tsv");
	parseWeekdays("id\tlithuanian\tname\ntuesday\tAntradienis\tSecond Day\n", wrong);
	CHECK_FALSE(wrong.empty());
	MapErrors few("weekdays.tsv");
	parseWeekdays("id\tlithuanian\tname\nmonday\tPirmadienis\tFirst Day\n", few);
	REQUIRE_FALSE(few.empty());
	CHECK(few.all()[0].find("1 weekdays, the week has 7") != std::string::npos);
}

TEST_CASE("calendar: the month's parts: 1 to 10 early, 11 to 20 middle, the rest late; four seasons") {
	CHECK(monthPart(1) == MonthPart::Early);
	CHECK(monthPart(10) == MonthPart::Early);
	CHECK(monthPart(11) == MonthPart::Middle);
	CHECK(monthPart(20) == MonthPart::Middle);
	CHECK(monthPart(21) == MonthPart::Late);
	CHECK(monthPart(31) == MonthPart::Late);
	CHECK(seasonOf(2) == Season::Winter);
	CHECK(seasonOf(3) == Season::Spring);
	CHECK(seasonOf(5) == Season::Spring);
	CHECK(seasonOf(6) == Season::Summer);
	CHECK(seasonOf(9) == Season::Autumn);
	CHECK(seasonOf(11) == Season::Autumn);
	CHECK(seasonOf(12) == Season::Winter);
}

TEST_CASE("calendar: sunrise and sunset at 55 degrees north: long summer days, short winter ones") {
	CHECK(hhmm(sunrise(MIDSUMMER)) == "04:38");
	CHECK(hhmm(sunset(MIDSUMMER)) == "22:01");
	CHECK(hhmm(sunrise(MIDWINTER)) == "08:45");
	CHECK(hhmm(sunset(MIDWINTER)) == "15:54");
	CHECK(sunElevation(MIDSUMMER, solarNoon(MIDSUMMER)) == doctest::Approx(58.4f).epsilon(0.01));
	CHECK(sunElevation(MIDWINTER, solarNoon(MIDWINTER)) == doctest::Approx(11.6f).epsilon(0.02));
	// Up in the north-east at midsummer, in the south-east at midwinter.
	CHECK(sunAzimuth(MIDSUMMER, sunrise(MIDSUMMER)) < 60.f);
	CHECK(sunAzimuth(MIDWINTER, sunrise(MIDWINTER)) > 120.f);
}

TEST_CASE("calendar: the day's parts follow the sun: dawn round sunrise, noon round its highest, dusk round sunset") {
	const int day = MIDWINTER;
	const double rise = sunrise(day), noon = solarNoon(day), set = sunset(day);
	CHECK(dayPart(day, rise - DAWN_HALF - 1) == DayPart::Night);
	CHECK(dayPart(day, rise - DAWN_HALF + 1) == DayPart::Dawn);
	CHECK(dayPart(day, rise + DAWN_HALF - 1) == DayPart::Dawn);
	CHECK(dayPart(day, rise + DAWN_HALF + 1) == DayPart::Morning);
	CHECK(dayPart(day, noon - NOON_HALF + 1) == DayPart::Noon);
	CHECK(dayPart(day, noon + NOON_HALF + 1) == DayPart::Evening);
	CHECK(dayPart(day, set - DAWN_HALF + 1) == DayPart::Dusk);
	CHECK(dayPart(day, set + DAWN_HALF + 1) == DayPart::Night);
	CHECK(dayPart(MIDSUMMER, 0) == DayPart::Night);
	CHECK(dayPart(MIDSUMMER, 9 * 60) == DayPart::Morning); // the summer sun long up
	CHECK(dayPart(MIDWINTER, 9 * 60) == DayPart::Dawn); // the winter one just rising
}

TEST_CASE("calendar: wait until dawn lands where the next dawn begins") {
	const int day = 3;
	const double midnight = (day - 1) * MINUTES_PER_DAY;
	const double dawn = midnight + sunrise(dayOfYear(day)) - DAWN_HALF;
	CHECK(nextDawn(midnight + 60) == doctest::Approx(dawn)); // at night: today's
	CHECK(nextDawn(dawn) == doctest::Approx(dawn + MINUTES_PER_DAY).epsilon(0.001)); // at dawn: tomorrow's
	CHECK(nextDawn(midnight + 14 * 60) > midnight + MINUTES_PER_DAY); // in the afternoon: tomorrow's
	GameTime t;
	t.minutes = nextDawn(midnight + 20 * 60);
	CHECK(dayPart(dayOfYear(t.day()), t.minuteOfDay() + 1) == DayPart::Dawn);
}

TEST_CASE("calendar: the time told: roughly for every party, exactly with the calendar") {
	GameTime t; // day 1, 9:00
	t.setClock(17 * 60 + 42);
	CHECK(roughDate(months(), dateOf(1)) == "Late, Of Cuckoos");
	CHECK(exactDate(months(), weekdays(), dateOf(1)) == "Third Day, 25 Of Cuckoos 1250");
	CHECK(timeText(months(), weekdays(), t, false) == "Late, Of Cuckoos, evening");
	CHECK(timeText(months(), weekdays(), t, true) == "Third Day, 25 Of Cuckoos 1250, 17:42");
	CHECK(roughDate(months(), Date{14, 9, 1251}) == "Middle, Of Rye Sowing");
	CHECK(exactDate(months(), weekdays(), Date{14, 9, 1251}) == "Fourth Day, 14 Of Rye Sowing 1251");
	CHECK(roughDate({}, Date{3, 2, 1250}) == "Early, Month 2"); // no table: still a text
}

TEST_CASE("calendar: the months table: twelve, January first, in order") {
	REQUIRE(months().size() == MONTHS);
	CHECK(months()[0].id == "january");
	CHECK(months()[6].name == "Of Linden");
	CHECK(months()[5].lithuanian == "Birželis");
	MapErrors errors("months.tsv");
	parseMonths("id\tlithuanian\tname\njanuary\tSausis\tOf Dryness\nmarch\tKovas\tOf Rooks\n", errors);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("the month here is 'february'") != std::string::npos);
	MapErrors few("months.tsv");
	parseMonths("id\tlithuanian\tname\njanuary\tSausis\tOf Dryness\n", few);
	REQUIRE(few.all().size() == 1);
	CHECK(few.all()[0].find("1 months, the year has 12") != std::string::npos);
}

TEST_CASE("calendar: the sundial: hour lines closer to noon than the hour's 15 degrees, the shadow on them") {
	CHECK(hourLineDeg(0) == doctest::Approx(0.f));
	CHECK(hourLineDeg(3) == doctest::Approx(39.3f).epsilon(0.01)); // 15:00: atan(sin 55 tan 45)
	CHECK(hourLineDeg(-3) == doctest::Approx(-39.3f).epsilon(0.01)); // 9:00, the west
	CHECK(hourLineDeg(6) == doctest::Approx(90.f)); // 18:00: due east
	CHECK(hourLineDeg(8) > 90.f); // 20:00: past east, towards the south
	const SundialShadow noon = sundialShadow(MIDSUMMER, solarNoon(MIDSUMMER));
	CHECK(noon.cast);
	CHECK(noon.angleDeg == doctest::Approx(0.f).epsilon(0.001)); // north, on the noon line
	const SundialShadow evening = sundialShadow(MIDSUMMER, solarNoon(MIDSUMMER) + 6 * 60);
	CHECK(evening.angleDeg == doctest::Approx(90.f).epsilon(0.001));
	CHECK(evening.length > noon.length); // the low sun's long shadow
	CHECK(noon.length > 0.f);
	CHECK(evening.length <= 1.f);
	CHECK_FALSE(sundialShadow(MIDWINTER, 0).cast); // night: none
}
