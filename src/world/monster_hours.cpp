#include "monster_hours.h"
#include <algorithm>
#include <cmath>

namespace {

// `percent` of the dice's average on their bonus, rounded: "2d4" 15 % stronger is "2d4+1". Never below 0 at the least.
Dice changed(Dice dice, int percent) {
	const float average = static_cast<float>(dice.min() + dice.max()) / 2.f;
	const int by = static_cast<int>(std::lround(average * static_cast<float>(percent) / 100.f));
	dice.bonus += std::max(by, -dice.min());
	return dice;
}

} // namespace

MonsterHour monsterHour(double minutes, bool openSky) {
	const GameTime time{minutes};
	return {dayPart(dayOfYear(time.day()), time.minuteOfDay()), openSky};
}

bool isNow(HourOf when, const MonsterHour& hour) {
	const bool night = hour.part == DayPart::Night;
	const bool twilight = hour.part == DayPart::Dawn || hour.part == DayPart::Dusk;
	switch (when) {
	case HourOf::Never:
		return false;
	case HourOf::Night:
		return night;
	case HourOf::Dusk:
		return twilight;
	case HourOf::Day:
		return !night && !twilight;
	case HourOf::Daylight:
		return !night && !twilight && hour.openSky;
	}
	return false;
}

MonsterStrength strengthAt(const MonsterRow& row, const MonsterHour& hour) {
	MonsterStrength s{.senses = 1.f, .attack = row.attack, .damage = row.damage, .shot = row.shot};
	for (const HourChange* change : {&row.stronger, &row.weaker}) {
		if (!isNow(change->when, hour))
			continue;
		const HourStep& step = change->step;
		s.senses = 1.f + static_cast<float>(step.sight) / 100.f;
		s.attack = static_cast<int>(std::lround(static_cast<float>(row.attack * (100 + step.attack)) / 100.f));
		s.damage = changed(row.damage, step.damage);
		if (row.shotRange > 0.f)
			s.shot = changed(row.shot, step.damage);
	}
	return s;
}

const char* hoursText(HourOf when) {
	switch (when) {
	case HourOf::Never:
		break;
	case HourOf::Night:
		return "at night";
	case HourOf::Day:
		return "by day";
	case HourOf::Dusk:
		return "at dawn and dusk";
	case HourOf::Daylight:
		return "in daylight";
	}
	return "never";
}
