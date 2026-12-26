#include "calendar.h"
#include "calendar_row.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>

namespace {

constexpr double RAD = std::numbers::pi / 180.0;
constexpr double TILT_DEG = 23.44; // the earth's axis: the sun's reach north and south over the year
constexpr int MIDWINTER = 354; // 21 December's day of the year
constexpr double NOON_MIDWINTER = 12 * 60 + 20, NOON_SHIFT = 60.0; // the user's clock: an hour later at midsummer
constexpr double HORIZON_DEG = -0.833; // the sun's top edge on the horizon (its radius and the air's bend)

int floorDiv(int a, int b) { return a / b - (a % b != 0 && (a < 0) != (b < 0) ? 1 : 0); }

// The sun's declination in degrees: TILT north at midsummer, south at midwinter.
double declination(int dayOfYear) {
	return -TILT_DEG * std::cos(2.0 * std::numbers::pi * (dayOfYear + 10) / DAYS_PER_YEAR);
}

// The hour angle in degrees of a minute: 0 at the sun's highest, 15 an hour.
double hourAngle(int dayOfYear, double minuteOfDay) { return (minuteOfDay - solarNoon(dayOfYear)) / 4.0; }

// Half the day's length as an hour angle in degrees.
double halfDayDeg(int dayOfYear) {
	const double phi = LATITUDE_DEG * RAD, delta = declination(dayOfYear) * RAD;
	const double c = (std::sin(HORIZON_DEG * RAD) - std::sin(phi) * std::sin(delta)) /
					 (std::cos(phi) * std::cos(delta));
	return std::acos(std::clamp(c, -1.0, 1.0)) / RAD;
}

} // namespace

int dayOfYear(const Date& date) {
	int days = date.day - 1;
	for (int m = 1; m < date.month; m++)
		days += MONTH_DAYS[m - 1];
	return days;
}

Date dateOf(int gameDay) {
	const int start = dayOfYear(Date{START_DAY, START_MONTH, START_YEAR});
	const int offset = start + gameDay - 1;
	Date d;
	d.year = START_YEAR + floorDiv(offset, DAYS_PER_YEAR);
	int left = offset - floorDiv(offset, DAYS_PER_YEAR) * DAYS_PER_YEAR;
	d.month = 1;
	while (left >= MONTH_DAYS[d.month - 1]) {
		left -= MONTH_DAYS[d.month - 1];
		d.month++;
	}
	d.day = left + 1;
	return d;
}

int gameDayOf(const Date& date) {
	const int start = dayOfYear(Date{START_DAY, START_MONTH, START_YEAR});
	return (date.year - START_YEAR) * DAYS_PER_YEAR + dayOfYear(date) - start + 1;
}

bool validDate(const Date& date) {
	return date.month >= 1 && date.month <= MONTHS && date.day >= 1 && date.day <= MONTH_DAYS[date.month - 1];
}

int dayOfYear(int gameDay) { return dayOfYear(dateOf(gameDay)); }

int weekdayOf(int gameDay) {
	const int offset = gameDay - 1 + START_WEEKDAY;
	return offset - floorDiv(offset, WEEKDAYS) * WEEKDAYS;
}

MonthPart monthPart(int dayOfMonth) {
	if (dayOfMonth <= 10)
		return MonthPart::Early;
	return dayOfMonth <= 20 ? MonthPart::Middle : MonthPart::Late;
}

const char* monthPartName(MonthPart part) {
	switch (part) {
	case MonthPart::Early:
		return "Early";
	case MonthPart::Middle:
		return "Middle";
	case MonthPart::Late:
		break;
	}
	return "Late";
}

DayPart dayPart(int dayOfYear, double minuteOfDay) {
	const double rise = sunrise(dayOfYear), set = sunset(dayOfYear), noon = solarNoon(dayOfYear);
	if (std::abs(minuteOfDay - rise) <= DAWN_HALF)
		return DayPart::Dawn;
	if (std::abs(minuteOfDay - set) <= DAWN_HALF)
		return DayPart::Dusk;
	if (std::abs(minuteOfDay - noon) <= NOON_HALF)
		return DayPart::Noon;
	if (minuteOfDay > rise && minuteOfDay < noon)
		return DayPart::Morning;
	if (minuteOfDay > noon && minuteOfDay < set)
		return DayPart::Evening;
	return DayPart::Night;
}

const char* dayPartName(DayPart part) {
	switch (part) {
	case DayPart::Dawn:
		return "dawn";
	case DayPart::Morning:
		return "morning";
	case DayPart::Noon:
		return "noon";
	case DayPart::Evening:
		return "evening";
	case DayPart::Dusk:
		return "dusk";
	case DayPart::Night:
		break;
	}
	return "night";
}

Season seasonOf(int month) {
	if (month >= 3 && month <= 5)
		return Season::Spring;
	if (month >= 6 && month <= 8)
		return Season::Summer;
	if (month >= 9 && month <= 11)
		return Season::Autumn;
	return Season::Winter;
}

const char* seasonName(Season season) {
	switch (season) {
	case Season::Spring:
		return "Spring";
	case Season::Summer:
		return "Summer";
	case Season::Autumn:
		return "Autumn";
	case Season::Winter:
		break;
	}
	return "Winter";
}

double solarNoon(int dayOfYear) {
	const double summer = (1.0 - std::cos(2.0 * std::numbers::pi * (dayOfYear - MIDWINTER) / DAYS_PER_YEAR)) / 2.0;
	return NOON_MIDWINTER + NOON_SHIFT * summer;
}

double sunrise(int dayOfYear) { return solarNoon(dayOfYear) - halfDayDeg(dayOfYear) * 4.0; }

double sunset(int dayOfYear) { return solarNoon(dayOfYear) + halfDayDeg(dayOfYear) * 4.0; }

float sunElevation(int dayOfYear, double minuteOfDay) {
	const double phi = LATITUDE_DEG * RAD, delta = declination(dayOfYear) * RAD;
	const double h = hourAngle(dayOfYear, minuteOfDay) * RAD;
	const double s = std::sin(phi) * std::sin(delta) + std::cos(phi) * std::cos(delta) * std::cos(h);
	return static_cast<float>(std::asin(std::clamp(s, -1.0, 1.0)) / RAD);
}

float sunAzimuth(int dayOfYear, double minuteOfDay) {
	const double phi = LATITUDE_DEG * RAD, delta = declination(dayOfYear) * RAD;
	const double h = hourAngle(dayOfYear, minuteOfDay) * RAD;
	// From the south, westward; the compass's from the north, eastward.
	const double fromSouth = std::atan2(std::sin(h), std::cos(h) * std::sin(phi) - std::tan(delta) * std::cos(phi));
	return static_cast<float>(std::fmod(fromSouth / RAD + 180.0 + 360.0, 360.0));
}

float hourLineDeg(double hoursFromNoon) {
	const double h = hoursFromNoon * 15.0 * RAD;
	return static_cast<float>(std::atan2(std::sin(LATITUDE_DEG * RAD) * std::sin(h), std::cos(h)) / RAD);
}

SundialShadow sundialShadow(int dayOfYear, double minuteOfDay) {
	const float e = sunElevation(dayOfYear, minuteOfDay);
	if (e <= 0.f)
		return {};
	constexpr float SHORTEST = 0.5f, LONGEST = 0.95f, HIGHEST = 60.f; // the midsummer sun's about
	const float low = std::clamp(1.f - e / HIGHEST, 0.f, 1.f);
	return {true, hourLineDeg((minuteOfDay - solarNoon(dayOfYear)) / 60.0), SHORTEST + (LONGEST - SHORTEST) * low};
}

namespace {
std::string monthName(const std::vector<MonthRow>& months, int month) {
	if (month >= 1 && month <= static_cast<int>(months.size()))
		return months[static_cast<size_t>(month - 1)].name;
	return std::format("Month {}", month);
}

std::string weekdayName(const std::vector<WeekdayRow>& weekdays, int weekday) {
	if (weekday >= 0 && weekday < static_cast<int>(weekdays.size()))
		return weekdays[static_cast<size_t>(weekday)].name;
	return std::format("Weekday {}", weekday + 1);
}
} // namespace

std::string roughDate(const std::vector<MonthRow>& months, const Date& date) {
	return std::format("{}, {}", monthPartName(monthPart(date.day)), monthName(months, date.month));
}

std::string exactDate(const std::vector<MonthRow>& months, const std::vector<WeekdayRow>& weekdays, const Date& date) {
	return std::format(
		"{}, {} {} {}",
		weekdayName(weekdays, weekdayOf(gameDayOf(date))),
		date.day,
		monthName(months, date.month),
		date.year
	);
}

std::string timeText(
	const std::vector<MonthRow>& months,
	const std::vector<WeekdayRow>& weekdays,
	const GameTime& time,
	bool exact
) {
	const Date date = dateOf(time.day());
	if (exact)
		return exactDate(months, weekdays, date) + ", " + time.clockText();
	return roughDate(months, date) + ", " + dayPartName(dayPart(dayOfYear(date), time.minuteOfDay()));
}

double nextDawn(double minutes) {
	const int day = static_cast<int>(std::floor(minutes / MINUTES_PER_DAY)) + 1;
	for (int d = day;; d++) {
		const double at = static_cast<double>(d - 1) * MINUTES_PER_DAY + sunrise(dayOfYear(d)) - DAWN_HALF;
		if (at > minutes + 0.5) // half a minute on: not the dawn the party stands in
			return at;
	}
}
