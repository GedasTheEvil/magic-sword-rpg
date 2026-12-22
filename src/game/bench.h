#ifndef BENCH_H
#define BENCH_H

// A benchmark run (plan perf-tools; docs/development.md, Performance): `bin/game --bench SCRIPT.txt` plays a script of
// tests/bench/ as a scenario run does (its virtual clock: the same frames every time), VSync off, times each pass of
// each frame and writes tests/out/bench/<name>.txt and .csv. tools/bench.sh (make bench) runs every spot.

#include <string>

namespace Bench {
// Once the window is up and the settings are applied: the timers on. `script`: the spot is its file name.
void start(const std::string& script);
[[nodiscard]] bool running();
// After each frame is drawn: its times taken. True once the time limit is over: end the game.
bool over(const std::string& map, int width, int height);
// Before the GL context goes: the files written, the summary line printed. `status`, or 1 when nothing was measured or
// written. Nothing outside a run.
int finish(int status);
} // namespace Bench

#endif
