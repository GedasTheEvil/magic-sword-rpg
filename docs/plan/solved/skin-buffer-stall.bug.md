# Skinned models: the frame waits 4 to 5 ms, maybe on the shared joint buffer

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-22, size S, prio low, needs nothing first.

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

## Cause (proven 2026-12-23)

`Skin::set` (`src/render/gl/skin.cpp`) writes each skinned model's joints with `glBufferSubData` into the start of one
shared uniform buffer that earlier draws, still queued, read: the driver waits for the GPU.

## Plan

* Prove it first: a new store per write (`glBufferData`, as `Batch::end` does), benchmark with the driver thread off. No
  change in Creatures: the cause is another one, look for it before changing more.
* Then the simplest that holds: the new store, or a ring of palettes bound with `glBindBufferRange` (offsets aligned to
  `GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT`). The shadow maps (`src/render/shadow_maps.cpp`) use the same `Skin::set`.
* Benchmark after, driver thread on and off; write the numbers here.

## Done

The new store per write (`newStore`, `src/render/gl/skin.cpp`), as `Batch::end` does, always as large as the shader's
block. The shadow maps draw through the same `Skin::set`. Test: `tests/unit/skin_test.cpp` (failed before the fix).

Measured 2026-12-23, the same GPU without a window (`SDL_VIDEO_DRIVER=offscreen`), 1920x1080, the first part of each
spot's path, old and new builds in turn. The machine was **busy** (other builds), so the waits are longer than above:
compare old with new, not with the table above. CPU ms a frame (average), each run:

| Spot | Driver thread | Build | FPS | All but the wait | Effects | Creatures | Sun shadows |
|---|---|---|---|---|---|---|---|
| village | on | old | 28.6, 29.2 | 34.78, 34.10 | 18.43, 17.58 | 0.48, 0.49 | 5.68, 5.74 |
| village | on | new | 67.6, 37.2 | 11.85, 21.09 | 0.42, 0.69 | 1.24, 2.25 | 1.64, 2.69 |
| village | off | old | 33.8, 30.6, 19.7 | 29.50, 32.53, 50.14 | 0.09, 0.10, 0.13 | 15.41, 16.65, 20.33 | 8.75, 9.75, 16.10 |
| village | off | new | 74.5, 63.5, 63.7 | 10.81, 12.67, 12.46 | 0.11, 0.12, 0.12 | 0.56, 0.70, 0.66 | 1.57, 1.83, 1.68 |
| hills | on | old | 26.4, 35.9 | 37.55, 27.69 | 18.27, 15.50 | 1.25, 0.58 | 4.49, 2.83 |
| hills | on | new | 63.2, 63.0 | 11.46, 12.20 | 0.96, 0.86 | 2.37, 2.57 | 1.07, 1.14 |
| hills | off | old | 28.4 | 34.92 | 0.09 | 17.68 | 9.71 |
| hills | off | new | 40.0 | 18.51 | 0.16 | 1.42 | 1.85 |

The rows with the driver thread off come from a trial build with the same GL calls behind a switch. Three shots of the
village, old and new: the same to the pixel.

`make bench`, machine idle, commit eb1915a (2026-12-23): village 94.4 FPS (was 63.4; at 1920x1080, before 1920x1008),
Effects 0.25 ms (was 5.09), Creatures 0.52, all but the wait 7.86 (was 15.39). Hills 106.4 FPS (was 103.7), all but the
wait 5.51 ms (was 8.02): the GPU limits it (9.10 ms a frame).

## Fixed when

* Village and hills: the 4 to 5 ms are gone from Effects (driver thread on) and from Creatures (off). If the whole wait
  goes, the village should reach about 85 to 90 FPS (an estimate).
* The skinned models and their shadows look the same.

## Play-test

`bin/game --play tests/play/skin-buffer-stall.txt`

* Pagirys village, F3 twice: Effects no longer the red row, higher FPS than before (62 to 80).
* Walkers and skinned monsters move as before, no torn or swapped poses, their shadows match.
