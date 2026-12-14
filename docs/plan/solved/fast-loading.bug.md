# Loading Pagirys takes 24 s: a vsync swap per decor and a slow walk grid

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs nothing first.

The game is small (Pagirys: one region, 1387 decor, 5 monsters), yet entering it takes about 24 s on the user's machine
(radeonsi, vsync on). Measured 2026-12-14 with perf and game.log, see Findings.

## Repro

1. `bin/game --quick` on a real display (vsync on). A headless run (xvfb, llvmpipe) has no vsync and hides most of it:
   there `--quick --shot` takes 8.7 s wall (58 s CPU, mostly llvmpipe drawing).
2. Watch the Loading screen, or read the timestamps in `game.log`.

## Expected

The village shows within a few seconds (target: under 4 s from party to world on the user's machine).

## Actual

From `game.log`: party ready 16:09:05, world drawn 16:09:29 (24 s). 17 s of that falls between the decor textures
(`tree_spruce.png` → `fern.png`), and 3 s between `fern.png` and the first monster model.

## Findings

1. **One vsync swap per decor (about 23 s, the main cause).** `ShowWorld` → `placeOutdoors` calls `LoadingScreen::step()`
   once per placed decor (`ShowWorldSteps` = 1 + decor count = 1388). Every `step()` draws the screen and calls
   `window_.swap()` (`src/game/loading_view.cpp:38`). With `SDL_GL_SetSwapInterval(1)` (`main.cpp`) each swap waits for
   the next vblank: 1388 × 16.7 ms ≈ 23 s. This came with plan loading-screen. The loads themselves are fast: textures
   and models are cached in `models`.
2. **The walk grid: every cell against every obstacle (about 1.2 s CPU).** `Fight::enter` → `Monsters::Monsters` →
   `WalkGrid::WalkGrid` (`src/world/monsters.cpp:37`) runs `none_of(decor, contains)` for each cell.
   `Obstacle::contains` → `Obstacle::local` (`src/world/collision.cpp:31`) computes `cos`/`sin` of the yaw on every
   call. perf, main thread: `__sincosf` 1.26 % of all samples, `Obstacle::contains` 0.54 %, `WalkGrid` 0.14 %, all
   under `Monsters::Monsters`. This matches the 3 s gap before the monster models.
3. Smaller: PNG decoding (`stbi__parse_zlib` 0.6 %), and the same `rat*.md3` clips loaded and compiled twice (once
   for `rat`, once for `rat_giant`: `Fight::enter` keys looks by the monster row, not by its model).

## Fix

1. **Throttle the loading screen.** `step()` keeps pumping events on every call (cheap), but redraws and swaps only
   when at least ~33 ms have passed since the last draw (SDL_GetTicks, or the game clock; virtual in scenarios). The
   last step always draws, so the bar ends full. Put the rule GL-free next to `ui::loadingFraction`
   (`src/core/loading_layout.h`), for example `bool ui::loadingRedraw(uint64_t lastMs, uint64_t nowMs, int done,
   int total)`, and unit-test it (name the plan): 1388 steps in 300 ms give at most ~10 redraws, and the last step
   draws. Do not turn off vsync for the game instead.
2. **Walk grid by obstacle, not by cell.** For each blocking obstacle, take the world AABB of its rotated box, visit
   only the cells whose centre falls inside it, and clear `open` where `contains` holds. Compute the yaw's cos/sin once
   per obstacle, not once per test (a `local` that takes them, or cached in `Obstacle`; keep `Obstacle` a plain
   aggregate if the maps build it as one). Unit test (name the plan): on `content/maps/test-region` and `pagirys`, the
   new grid's `open` and `heights` equal those from the old brute-force loop (keep that loop in the test as the
   reference).
3. **Log the load phases in ms.** A scoped timer (core, `GameClock` or `std::chrono::steady_clock`) logs one line per
   phase: `LoadWorld`, view build, `placeOutdoors`/`placeIndoors`, `Fight::enter`, lighting and shadow setup, total.
   Format: `INFO [load] place decor: 412 ms`. Today's log has whole seconds only, which hid this. It also shows the
   next regression.
4. Optional, if cheap: share the monster clips by model name in `Fight::enter` (load `rat` once, two textures).

Out of scope: per-frame cost (`ObstacleGround` scanning every obstacle), compressed or packed textures, threading
the decode. Revisit only if the phase log from fix 3 still shows a phase over ~1 s on the user's machine.

## Measure

Before and after with `tools/baseline.sh` and `hyperfine` (installed):
`hyperfine -w1 -r5 'xvfb-run -a timeout -k 5 120 bin/game --no-sound --quick --shot tmp/perf/a.png'` (headless:
shows fixes 2 and 4, not fix 1). For fix 1, the phase log from fix 3 on the user's run is the proof. `perf record -g`
works (`perf_event_paranoid` = 1 on this machine); split by thread with `perf report --comm game` to leave out
llvmpipe.

## Fixed when

* A test that names the plan fails before the fix and passes after it (the redraw throttle, the grid equality).
* On the user's machine, `game.log` shows party → world under 4 s for Pagirys, with the phase lines.

## Play-test

* `bin/game --quick`: the Loading bar fills smoothly and the village shows within a few seconds, not ~25 s.
* Walk through a door to another map and back: both loads are quick, and the bar still moves.
* Monsters still path around trees and houses as before (the walk grid did not change).
