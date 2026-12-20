# Map metadata shared by regions and indoor maps: one header parser, faction, music, ambience, wake place

Status: draft 2026-12-20, size M, needs nothing first.

## Problem

Several drafts add a map line to both map formats: `faction` ([reputation](reputation.feature.draft.opus.md)),
`music` ([map-music](map-music.feature.draft.opus.md)), `ambience` ([nature-ambience](nature-ambience.feature.draft.opus.md)),
and [kernave-city](kernave-city.feature.draft.opus.md) plus three towns need them all. Today:

* `region.map` and indoor maps parse their lines in two if-chains (`region.cpp` `parseRegionText`, `indoor.cpp`) that
  repeat `decor`, `monster`, `door`; `PlacedDecor` (`region.h`) vs `IndoorDecor` (`indoor.h`).
* `World = variant<Outdoors, Indoors>` is branched ~41 times (exploration.cpp 17, world_scene.cpp 15, main.cpp 4, ...);
  `obstacles`, `looks` duplicated in both (`world_scene.h`); `placeOutdoors` / `placeIndoors` near copies
  (`world_scene.cpp`); the map name picked by a ternary (`main.cpp`).
* The wake place after the party goes down is `FIRST_VILLAGE = "pagirys"` (`exploration.cpp:37`).
* No world coordinates for regions ([world-map](world-map.feature.draft.opus.md)).

## Plan

* `MapHeader {name, title, faction, music, ambience, wake}` parsed by one function in `map_lines` for both formats;
  an indoor map without a line inherits it from the region its exit leads to. `bin/mapcheck` checks each once.
* `MapCommon` (name, obstacles, looks, header) in both `Outdoors` and `Indoors`, reached by `common(world)`; drop
  the branches that only read those. One `placeDecor` taking a height function.
* Wake place from data: the region's `wake` line (Pagirys: its current spot), later the last inn or temple.
* `content/tables/regions.tsv` (id, title, faction, world x/y) only if world-map is picked up first; otherwise leave it
  to that plan.
* No behaviour change: same maps, same shots (`make shot`, the scenarios).

Benefits: kernave-city, pagan-town, order-town, slavic-town, map-music, nature-ambience, reputation, world-map,
traps-secret-doors, cave-doors.
