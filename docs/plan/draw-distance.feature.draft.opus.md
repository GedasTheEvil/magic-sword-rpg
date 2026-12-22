# Draw distance: a far limit for decor and models, tuned by the frame-time numbers

Status: draft 2026-12-21, size M, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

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
