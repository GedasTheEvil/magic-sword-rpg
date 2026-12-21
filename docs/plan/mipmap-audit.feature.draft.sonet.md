# Mipmaps: every texture drawn in the 3D world mipmapped, measured

Status: draft 2026-12-21, size S, needs [perf-tools](perf-tools.tooling.draft.opus.md) first.

## Idea

Most world textures already load `TexFilter::Mipmapped` (trilinear + anisotropic, `src/render/textures.h`). Check
every texture the 3D view draws is mipmapped (model textures from `.glb`/MD3, terrain surfaces, water, sky, decor
cards, hair cards), fix the ones that are not, and measure with [perf-tools](perf-tools.tooling.draft.opus.md).

## Plan

* List every texture load path (`LoadPNG`, glTF image loads, generated textures) and its filter; any 3D one without
  mipmaps gets them. UI textures stay `Flat`.
* Alpha-cut textures (hair cards, leaves; alpha cutout): mipmaps thin them out at distance; keep coverage (alpha to
  coverage or scaled alpha per mip level) if they visibly vanish.
* Benchmark before and after (perf-tools); write the numbers here. Expect less shimmer more than more FPS.

## Play-test

* Look across a forest and a field far away: no shimmer on leaves and grass, far trees keep their leaves.
