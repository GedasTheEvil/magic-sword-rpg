# Outdoor regions: heightmap, surface map, placed things, terrain drawing

Status: draft 2026-12-11, size L, needs nothing first.

## Idea

The first map kind: an outdoor region as decided in [design.md](../design.md#maps) (grill 2026-12-11). Replaces the bootstrap ring in
`src/game/main.cpp`.

## Plan

* `src/world/`: a new GL-free library between `model` and `render` (a row in the makefile and `make layers`): the
  line parser (keywords, `#` comments, line-numbered errors), `Region` (heights, surfaces, water, edges, placed
  things), the height at any point (bilinear) and the surface at any point.
* The region file as in design.md: `region`, `heights` (16-bit grey PNG, scale, base), `surfaces` (indexed PNG) with
  `surface N kind` legend lines, `water`, `edge` (stored, used by map-links), `model`, `monster` (drawn standing,
  no AI yet), `door` (stored, used by map-links). Unknown keywords are errors.
* Grid: 2 m cells, 256 x 256. A 16-bit PNG load (stb_image's `stbi_load_16`).
* Terrain drawing: a mesh per chunk (e.g. 32 x 32 cells) from the heights, textured by surface kind with blending at
  the cell edges, normal maps (`<name>_n.png`, the `wall-normal-maps` path of `lighting.cpp`). The water as a flat
  plane at the water height.
* Surface textures and their normal maps from a Python tool (`tools/textures/surfaces.py` from dungeon-crawl as the
  start): grass, dirt, sand, road, rock, water bed.
* `bin/game --map content/maps/<name> [--at X Z]`; without `--at`, a `start X Z` line of the region. The camera
  follows the ground (the real movement comes in first-person-movement).
* `tools/map/render.py` (or a C++ `bin/maprender` on the `world` library): the top-down PNG (shaded heights,
  contours every 5 m, surface colours, labelled marks).
* A hand-made test region `content/maps/test-region/` (small hills, a lake, a road, a few trees and monsters).
* Unit tests: the parser (every keyword, the errors), height and surface lookups.

## Play-test

* `bin/game --map content/maps/test-region`: walk around; the ground follows the hills, grass and road show their
  textures with relief, the lake is flat water, trees and monsters stand on the ground.
