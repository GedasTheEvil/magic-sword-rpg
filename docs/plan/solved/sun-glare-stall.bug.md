# Looking at a low sun halts the CPU until the GPU is done

Status: solved 2026-12-27 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-26, size S, prio low, needs nothing first.

## Repro

1. `tools/bench.sh mist` (Belozersk at dawn, the party turns past the rising sun), or F3 twice in the game while looking
   at a low sun: the row "Sun glare".

## Expected

* The glare costs next to nothing, wherever the party looks.

## Actual

* `SunOpen` (`src/game/world_scene.cpp`) reads the depth round the sun back with `glReadPixels` in the same frame: the CPU
  stands still until the GPU has drawn everything, then the two no longer work side by side. On 2026-12-26 "Sun glare" took
  10.3 ms of CPU on average over the path (p95 26 ms), 46 FPS against 69 at noon in the same town. The machine was busy
  with a push check then: measure again when idle.

## Fix

* Read into a pixel buffer object (a ring of two or three, a `glFenceSync` each) and use the newest one that is ready: the
  glare follows the sun one to three frames late, which its fade hides. No wait when none is ready: the last value stays.
* A scenario run and `--shot` must stay reproducible: read there at once, as now.
* On a change of map or a jump of the view the old values are dropped.

## Fixed when

* A test that names the plan fails before the fix and passes after it (the ring's choice of a value, without GL).
* `tools/bench.sh mist` on the idle machine: "Sun glare" under 0.5 ms.

## Measured

2026-12-27, idle machine, real window 1920x1080, `tools/bench.sh mist` twice: "Sun glare" 0.06 ms of CPU on average (p95
0.16, max 0.43), 108 and 102 FPS; "Wait (swap)" 2.2 and 2.7 ms on average.

## Play-test

* `bin/game --play tests/play/sun-glare-stall.txt` (Belozersk at sunrise): look at the sun, walk behind a house and out
  again: the glare goes and comes as before, the FPS stay even.
