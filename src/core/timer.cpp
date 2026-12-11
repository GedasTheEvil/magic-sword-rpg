#include "timer.h"
#include <chrono>

namespace {
bool gVirtualClock = false;
int gVirtualMs = 0;
int gLeadMs = 0;

// Real time: ms since the first call (about program start).
int realMs() {
	using Clock = std::chrono::steady_clock;
	static const Clock::time_point START = Clock::now();
	return static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - START).count());
}
} // namespace

void GameClock::enableVirtual() { gVirtualClock = true; }

void GameClock::resetVirtual(int ms) {
	gVirtualClock = true;
	gVirtualMs = ms;
}

void GameClock::advance(int ms) { gVirtualMs += ms; }

void GameClock::setLead(int ms) { gLeadMs = ms; }

int GameClock::now() { return gVirtualClock ? gVirtualMs + gLeadMs : realMs(); }

Timer::Timer() {
	time_start = GameClock::now();
	ticks = DEFAULT_TIMER_MS;
}

Timer::Timer(int defT) {
	time_start = GameClock::now();
	ticks = defT;
}

Timer::~Timer() {}

bool Timer::TimePassed() {
	int xxx = GameClock::now();
	if (xxx - time_start >= ticks) {
		time_start = GameClock::now();
		return true;
	}
	return false;
}

bool Timer::TimePassed(bool noRepeat) {
	int xxx = GameClock::now();
	if (xxx - time_start >= ticks) {
		if (!noRepeat)
			time_start = GameClock::now();
		return true;
	}
	return false;
}

void Timer::Reset() { time_start = GameClock::now(); }