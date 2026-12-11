# Outdoor regions: heightmap, surface map, placed things, terrain drawing

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs nothing first.

## Idea

The first map kind: an outdoor region as decided in [design.md](../../design.md#maps) (grill 2026-12-11). Replaces the bootstrap ring in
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

## Done

* `src/world/` (`libworld.a`): `map_lines` (line format, `LineReader` against a usage string), `png_grid` (16-bit grey
  through stb, indexed PNGs decoded by hand: stb gives colours, not indices), `region` (parse, build, load, lookups).
  stb moved from the render library to base so the GL-free libraries decode PNGs.
* Terrain: `src/game/terrain_view.*`, chunks of 32 x 32 cells, four triangles round each cell's centre, a pass per
  surface kind (opaque by a triangle's first kind, later kinds blended by vertex alpha). Textures from
  `tools/textures/terrain.py` (dungeon-crawl's helpers; named for the terrain, not `surfaces.py`).
* Daylight stand-in until plan outdoor-lighting: ambient, a far point light, haze (`DrawScene`).
* Trees: `tools/blender/models/trees.py` (oak, pine) into `media/models/decor/`.
* Monsters are sized by `MONSTER_SIZE` in `main.cpp` until plan data-tables.
* `tools/map/render.py` with `render_test.py` (in `make check`).

## Play-test

* `bin/game` (the test region; same as `bin/game --map content/maps/test-region`): walk the road east and up the
  hills; the view follows the ground, grass, road, sand and rock show their textures with relief and blend at the edges.
* The lake south of the road is flat water with a sand shore; a crocodile lies on the shore.
* Oaks and pines, rats, scorpions, bats and a mummy (north-west hill) stand on the ground, none floating or sunk.
* `python3 tools/map/render.py content/maps/test-region` writes `tmp/map-test-region.png`: the same region from above.
