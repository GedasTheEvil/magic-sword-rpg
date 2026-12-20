# A kept decor tool: scatter by surface and area, place a house set

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

Pagirys has ~1426 hand-written `decor` lines, placed by "a one-off script not kept" (its `region.map`);
`tools/map/region_gen.py` leaves decor to the author. [kernave-city](../kernave-city.feature.draft.opus.md) and three
towns ([pagan-town](../pagan-town.feature.draft.opus.md), [order-town](../order-town.feature.draft.opus.md),
[slavic-town](../slavic-town.feature.draft.opus.md)) each need a forest scatter and a village layout again.

## Plan

* `tools/map/decor.py`: `scatter REGION --kind tree,bush --surface grass,forest --area x0,z0,x1,z1 --density N --seed S`
  (keeps off roads, water, steep slopes and existing decor; min spacing) and `place REGION --set houses.tsv --at x,z
  --turn deg` (a house set: a group of decor with offsets, flattened ground under each via `terrain.py`).
* Writes the lines in a marked block of `region.map` (`# decor.py scatter <args>`), so a rerun replaces its own block
  only and hand-placed lines stay.
* Tests (`tools/map/decor_test.py`); `bin/mapcheck` clean on the result; shown with `tools/map/render.py`.
* No change to Pagirys unless asked.

Benefits: kernave-city, pagan-town, order-town, slavic-town, world-map regions.
