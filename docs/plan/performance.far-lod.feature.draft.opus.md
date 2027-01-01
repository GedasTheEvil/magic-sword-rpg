# Low-poly stand-ins for far-away models (level of detail)

Status: draft 2026-12-21, size L, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

Baseline 2026-12-22 (`make bench`, commit 9c95172, 1920x1008, AMD Renoir; FPS, CPU ms, GPU ms): village 63.4, 15.39, 9.12;
forest 74.8, 12.94, 8.48; hills 103.7, 8.02, 7.15; dungeon 183.1, 1.75, 5.23.
3.8 million triangles a frame in the village, 3.3 in the forest, but the CPU is the limit: little gain now.
About 4 to 5 ms of the CPU time in village and hills is a wait: [skin-buffer-stall](solved/skin-buffer-stall.bug.md).

Measured again 2026-12-26 with all five towns done (8ffc9e93, same window and GPU, idle machine; FPS, CPU ms, GPU ms):
village 115, 7.57, 8.46; forest 131, 6.99, 7.44; hills 115, 6.33, 8.67; dungeon 201, 1.71, 4.90; medvegalis 120, 6.16,
8.23; belozersk 115, 6.19, 8.64; ritterburg 104, 7.34, 9.59. The slowest 5 % of frames stay under 11 ms (90 FPS), so it
stays postponed until a spot falls under 60. The GPU is the limit everywhere outdoors: sun shadows 1.9 to 3.1 ms, decor
1.6 to 3.7, ground 2.0 to 2.8.

## Idea

Far-away models (trees, buildings, walkers, monsters) drawn as low-poly stand-ins, if
[perf-tools](solved/perf-tools.tooling.md) shows triangle count or vertex work matters (not draw calls, not
fill rate). Likely pairs with [draw-distance](performance.draw-distance.feature.draft.opus.md).

## Plan

* Measure first: triangles and time in the decor/model pass at the benchmark spots; skip the plan if it is not the cost.
* LOD levels made in the Blender 5 build scripts ([modeling.md](../modeling.md)): a decimated mesh per level in the
  same `.glb` (named by convention, e.g. `_lod1`, `_lod2`), skinned ones keep the skeleton; maybe a flat impostor card
  for the farthest trees.
* Engine: pick the level by screen size or distance with hysteresis; cross-fade (dither) between levels so no pop.
* Start with the models that are many and dense (forest trees, bushes), then buildings, then walkers.
* Measure after; write the numbers here.

## Play-test

* Walk out of a forest and look back: the trees do not pop or change shape as you walk away.
* FPS counter in the densest forest shows the gain against the numbers here.
