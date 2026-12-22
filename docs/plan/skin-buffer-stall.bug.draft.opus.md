# Skinned models: the frame waits 4 to 5 ms, maybe on the shared joint buffer

Status: draft 2026-12-22, size S, prio low, needs nothing first.

## Repro

1. `make bench` on the user's GPU (AMD Renoir, Mesa radeonsi), machine idle.
2. The same spot with Mesa's driver thread off: `SDL_VIDEO_DRIVER= mesa_glthread=false bin/game --bench
   tests/bench/village.txt`.

## Expected

A pass's CPU time is about the work it does.

## Actual

Measured 2026-12-22, commit 9c95172, 1920x1008, CPU ms a frame (average):

| Spot | Driver thread | FPS | All but the wait | Effects | Creatures |
|---|---|---|---|---|---|
| village | on (default) | 63.4 | 15.39 | 5.09 (3 draws) | 0.37 |
| village | off | 66.5 | 14.73 | 0.10 | 4.74 (27 draws) |
| hills | on (default) | 103.7 | 8.02 | 4.07 (1 draw) | 0.27 |
| hills | off | 105.4 | 7.90 | 0.04 | 3.79 (15 draws) |

"Effects" is only where the game thread catches up with the driver thread; the time belongs to Creatures (GPU 0.2 to
0.4 ms). A `perf` profile of the village shows no hot code for it: a wait, not work.

## Suspected cause (not proven)

`Skin::set` (`src/render/gl/skin.cpp`) writes each skinned model's joints with `glBufferSubData` into the start of one
shared uniform buffer that earlier draws, still queued, read: the driver may wait for the GPU.

## Plan

* Prove it first: a new store per write (`glBufferData`, as `Batch::end` does), benchmark with the driver thread off. No
  change in Creatures: the cause is another one, look for it before changing more.
* Then the simplest that holds: the new store, or a ring of palettes bound with `glBindBufferRange` (offsets aligned to
  `GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT`). The shadow maps (`src/render/shadow_maps.cpp`) use the same `Skin::set`.
* Benchmark after, driver thread on and off; write the numbers here.

## Fixed when

* Village and hills: the 4 to 5 ms are gone from Effects (driver thread on) and from Creatures (off). If the whole wait
  goes, the village should reach about 85 to 90 FPS (an estimate).
* The skinned models and their shadows look the same.

## Play-test

* Pagirys village, F3 twice: Effects no longer the red row, higher FPS than before (62 to 80).
* Walkers and skinned monsters move as before, no torn or swapped poses, their shadows match.
