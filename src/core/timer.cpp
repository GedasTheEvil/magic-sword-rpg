#include "timer.h"
#include <charconv>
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

std::optional<int> parseClock(std::string_view text) {
	const size_t colon = text.find(':');
	if (colon == std::string_view::npos || colon == 0 || colon > 2 || text.size() != colon + 3)
		return std::nullopt;
	int h = -1, m = -1;
	const std::string_view hh = text.substr(0, colon), mm = text.substr(colon + 1);
	if (std::from_chars(hh.data(), hh.data() + hh.size(), h).ptr != hh.data() + hh.size() ||
		std::from_chars(mm.data(), mm.data() + mm.size(), m).ptr != mm.data() + mm.size())
		return std::nullopt;
	if (h < 0 || h > 23 || m < 0 || m > 59)
		return std::nullopt;
	return h * 60 + m;
}
