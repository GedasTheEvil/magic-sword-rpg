# Outdoor and indoor map formats, loader and checker

Status: draft 2026-12-11, size L, needs nothing first. Won't do 2026-12-11: split after the grill into map-outdoor, map-tools, map-indoor, map-links, map-movers and map-check; the decisions are in design.md (Maps).

## Idea

The world is outdoor regions (heightmap terrain, water, roads, placed models: trees, houses, rocks, monsters, NPCs)
and indoor maps (dungeons, caves, houses) entered through doors. Both need a text format agents can read and write,
a GL-free loader in its own library (`src/world/`), and a checker like dungeon-crawl's `bin/levelcheck`: every map
loads, every door leads somewhere and back, every spawn stands on walkable ground, every place is reachable.

## Plan

* Decide indoor geometry first (open question in [design.md](../../design.md#open-questions)): free 3D rooms (sectors,
  as MM's indoor maps) or a grid of cells with heights (simpler to check and to edit, dungeon-crawl's sub-cell
  experience). Write the decision into design.md.
* Outdoor: a heightmap (PNG, 16-bit or 8-bit grey, a metre scale in the map file) and a tile-type map (grass, sand,
  water, road, ...) per region; a text file lists the placed things.
* `src/world/` library (no GL), between `model` and `render`; a row in the makefile and `make layers`.
* `bin/mapcheck content/maps/*`: no warnings on every shipped map (an AGENTS.md rule, as dungeon-crawl's campaign
  levels).
* `bin/game --map PATH` loads one; the bootstrap ring goes.
* Unit tests of the loader and the checker.

## Play-test

* `bin/game --map content/maps/test-region`: walk the region; the terrain follows the heightmap, the placed models
  stand on the ground.
