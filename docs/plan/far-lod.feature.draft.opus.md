# Low-poly stand-ins for far-away models (level of detail)

Status: draft 2026-12-21, size L, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

## Idea

Far-away models (trees, buildings, walkers, monsters) drawn as low-poly stand-ins, if
[perf-tools](solved/perf-tools.tooling.md) shows triangle count or vertex work matters (not draw calls, not
fill rate). Likely pairs with [draw-distance](draw-distance.feature.draft.opus.md).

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
