#ifndef TIMER_H
#define TIMER_H
#include <optional>
#include <string_view>
constexpr int DEFAULT_TIMER_MS = 100;

// Time source for all game timers. Real time (ms since startup) by default; the game and the scenario tests switch
// to a virtual clock that only moves when advanced, a tick at a time, so a run is the same each time its input is
// (plan input-journal: a recording replays).
namespace GameClock {
void enableVirtual();
void resetVirtual(int ms); // virtual mode on, the time set to ms (the unit tests: every case starts the same)
void advance(int ms);
// Added to the virtual time while a frame is drawn between two ticks: the real time since the last tick, so the
// drawing moves smoothly; 0 again before any input or update.
void setLead(int ms);
int now();
} // namespace GameClock

// "HH:MM" (00:00 to 23:59) as minutes of the day; none for anything else (plan time-of-day: the game clock's `time`).
[[nodiscard]] std::optional<int> parseClock(std::string_view text);

class Timer {
  private:
	int time_start;
	int ticks;

  public:
	Timer();
	Timer(int defT);
	~Timer();
	[[nodiscard]] bool TimePassed();
	[[nodiscard]] bool TimePassed(bool noRepeat);
	void Reset();
	void SetInterval(int ms) { ticks = ms; }
};

#endif
