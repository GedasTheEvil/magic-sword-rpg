# Map metadata shared by regions and indoor maps: one header parser, faction, music, ambience, wake place

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

Several drafts add a map line to both map formats: `faction` ([reputation](../reputation.feature.draft.opus.md)),
`music` ([map-music](../map-music.feature.draft.opus.md)), `ambience` ([nature-ambience](../nature-ambience.feature.draft.opus.md)),
and [kernave-city](../kernave-city.feature.draft.opus.md) plus three towns need them all. Today:

* `region.map` and indoor maps parse their lines in two if-chains (`region.cpp` `parseRegionText`, `indoor.cpp`) that
  repeat `decor`, `monster`, `door`; `PlacedDecor` (`region.h`) vs `IndoorDecor` (`indoor.h`).
* `World = variant<Outdoors, Indoors>` is branched ~41 times (exploration.cpp 17, world_scene.cpp 15, main.cpp 4, ...);
  `obstacles`, `looks` duplicated in both (`world_scene.h`); `placeOutdoors` / `placeIndoors` near copies
  (`world_scene.cpp`); the map name picked by a ternary (`main.cpp`).
* The wake place after the party goes down is `FIRST_VILLAGE = "pagirys"` (`exploration.cpp:37`).
* No world coordinates for regions ([world-map](../world-map.feature.draft.opus.md)).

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

## As built

* `MapHeader` (`src/world/map_lines.h`): `HeaderValue {value, line}` per line (`region`/`indoor NAME`, `title WORDS...`,
  `faction`, `music`, `ambience`, `wake`), read by `readHeaderLine` in both parsers; each once; `none` for faction,
  music, ambience or wake says none and is not inherited. `loadIndoor` fills the missing four from the region its first
  `exit` leads to (`inheritFromExit`, `readMapHeader`). `RegionText::name` and `IndoorMap::name` are now `header.name`.
* `decor` and `monster` lines read by one function each for both kinds (`readPlacedDecor`, `readPlacedMonster`);
  `IndoorDecor` is gone (`PlacedDecor` has a `y`, as `PlacedMonster`). `once` shared as `firstTime`. The `door` lines
  stay apart: their forms differ (a point outdoors, a sector's wall indoors), nothing to share but the keyword.
* `MapCommon {name, header, obstacles, looks}` in `Outdoors` and `Indoors`; `common(world)`, `groundOf(world)`,
  `decorOf(world)`; one `placeDecor` taking a height function. The branches that only read those went (EnterFight's
  obstacles, looksHere, obstaclesHere, runWorld's ground, the move's ground, ShowWorldSteps, the decor placing, the
  minimap's decor, TakeTrip's ground, main.cpp's map name).
* Wake: `wake MAP` (the party wakes at that map's start; none: at this map's own), `wakeTrip` (`links.h`); Pagirys and
  both test regions say `wake pagirys`, the bat cave and test dungeon inherit it. `bin/mapcheck` checks the wake map
  is there and has a start (`checkHeader`, once per map for both kinds); faction, music and ambience are left to the
  plans that read them (no table or files yet).
* Left out: `content/tables/regions.tsv` (world-map is not picked up first: left to that plan). Nothing reads `title`
  yet (the loading screen and the arrival message still show the map's name).
