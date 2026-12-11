# Region generator and terrain editing tool

Status: draft 2026-12-11, size M, needs [map-outdoor](map-outdoor.feature.draft.opus.md) first.

## Problem

Regions are 256 x 256 cells of heights and surfaces: too many to write by hand. Decided in [design.md](../design.md#maps).

## Plan

* `tools/map/region_gen.py NAME --seed N`: the first draft of a region: seeded noise hills, a river or lake under the
  water height, roads between given points, flat spots for towns (`--flat X,Z,R`), surfaces from height and slope.
  Writes `heights.png`, `surfaces.png` and a skeleton `region.map`; refuses to overwrite an existing region.
* `tools/map/terrain.py REGION raise|lower|flatten|smooth|paint X Z RADIUS [AMOUNT|SURFACE]`: edits the PNGs in place.
  From the first draft on, the PNGs are the source: never generate a region again (AGENTS.md gets the rule, as
  dungeon-crawl's levels).
* Python tests of both tools (`make check` runs them).
