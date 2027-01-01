# Draw distance: a far limit for decor and models, tuned by the frame-time numbers

Status: draft 2026-12-21, size M, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

Baseline 2026-12-22 (`make bench`, commit 9c95172, 1920x1008, AMD Renoir; FPS, CPU ms, GPU ms): village 63.4, 15.39, 9.12;
forest 74.8, 12.94, 8.48; hills 103.7, 8.02, 7.15; dungeon 183.1, 1.75, 5.23.
Decor 841 draws, 3.75 ms CPU, 3.21 ms GPU in the village; 844 draws, 3.79 and 2.78 ms in the forest.
About 4 to 5 ms of the CPU time in village and hills is a wait: [skin-buffer-stall](solved/skin-buffer-stall.bug.md).

Measured again 2026-12-26 with all five towns done (8ffc9e93, same window and GPU, idle machine; FPS, CPU ms, GPU ms):
village 115, 7.57, 8.46; forest 131, 6.99, 7.44; hills 115, 6.33, 8.67; dungeon 201, 1.71, 4.90; medvegalis 120, 6.16,
8.23; belozersk 115, 6.19, 8.64; ritterburg 104, 7.34, 9.59. The slowest 5 % of frames stay under 11 ms (90 FPS), so it
stays postponed until a spot falls under 60. The GPU is the limit everywhere outdoors: sun shadows 1.9 to 3.1 ms, decor
1.6 to 3.7, ground 2.0 to 2.8.

## Idea

Only if [perf-tools](solved/perf-tools.tooling.md) shows decor and models cost much outdoors: stop drawing them
past a distance, hidden by the haze (`world/daylight.h` fogStart/fogDensity, farClip) so nothing pops in plain sight.

## Plan

* Measure first (perf-tools benchmark spots); write the numbers here before and after.
* Per-kind far limit (small decor such as grass and bushes near, trees and buildings far, landmarks always), culled
  by distance to the camera on top of the frustum; fade out (alpha or dither) over the last few metres, not a pop.
* Tie the limit to the haze so the fog hides the edge; terrain chunks keep the current range.
* A setting (near/normal/far) on the Graphics tab ([graphics-options](solved/graphics-options.feature.md)) if the gain is large. The tab is full (7 rows, perf-tools):
  make room first (`mainMenuLayout` in `src/rules/main_menu.cpp`: lower rows for an eighth, a scrolled list for more).
* mapcheck untouched (draw-only change).

## Play-test

* Walk across an open region: no decor pops in, the distance looks as before through the haze.
* FPS counter shows the gain against the numbers in this plan.
