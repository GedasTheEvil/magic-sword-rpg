#include "game_time.h"

#include <algorithm>
#include <cmath>
#include <format>

void GameTime::pass(float seconds) {
	minutes += static_cast<double>(std::clamp(seconds, 0.f, MAX_FRAME_SECONDS) * GAME_MINUTES_PER_REAL_SECOND);
}

int GameTime::day() const { return static_cast<int>(std::floor(minutes / MINUTES_PER_DAY)) + 1; }

double GameTime::minuteOfDay() const { return minutes - static_cast<double>(day() - 1) * MINUTES_PER_DAY; }

int GameTime::hour() const { return static_cast<int>(minuteOfDay()) / 60; }

int GameTime::minute() const { return static_cast<int>(minuteOfDay()) % 60; }

std::string GameTime::clockText() const { return std::format("{:02}:{:02}", hour(), minute()); }

void GameTime::setClock(int minuteOfDay) {
	minutes = static_cast<double>(day() - 1) * MINUTES_PER_DAY + std::clamp(minuteOfDay, 0, MINUTES_PER_DAY - 1);
}
