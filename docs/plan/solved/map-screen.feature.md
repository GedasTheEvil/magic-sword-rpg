# Map screen: the current area, as far as the party has seen it

Status: solved 2026-12-18 (play-tested by the user). Was: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-15, size M, needs [cartography](cartography.feature.md) first.

## Idea

From the user (2026-12-15): a map screen of the current area (the outdoor region or the indoor map the party is in),
showing only the parts the party has visited. Needs cartography: the same knowledge gate as the world map.

## Plan

* Explored cells per map: a grid over the region or indoor map (minimap cell size or coarser, implementer's choice),
  a cell marked once the party came within a sight radius of it (a few tens of metres outdoors, less indoors; walls
  need not block it). GL-free, in `src/world/` next to `minimap.*`; kept per map for the whole game (leaving and
  coming back keeps it).
* The screen: a full screen as plan [full-screen-screens](full-screen-screens.feature.md) makes them, north up,
  the area's tones as the minimap draws them (`minimapTones` over the whole map), unexplored cells blank parchment.
  Party arrow, doors and region exits seen so far; monsters not shown. Zoom/scroll if a whole region does not fit
  readably, implementer's choice.
* Key: M opens this screen; the world map of plan cartography moves to a button or tab on it (MM's way: local map
  first). Esc or M closes. The world pauses while it is open.
* Gate: without cartography in the party (`knows(party, cartography)`), M gives cartography's refusal line, no screen.
  The explored grid fills anyway, so a party that learns cartography later sees where it has been.
* The minimap stays as it is (shows everything around the party, for everyone).
* Saves: none yet; once a save format exists, the explored grids go into it (AGENTS.md, Save games).
* Unit tests: cells marked by walking, unmarked beyond the radius, kept after a map change and back, the gate.

## Done

* `world/explored.*`: an `ExploredGrid` per map in `GameState::maps` (`MapMemory`), 4 m cells outdoors (128 a side over
  Pagirys), 1 m indoors round the sectors; sight 30 m outdoors, 6 m indoors, walls not blocking; marked each frame;
  made at the first visit (`EnterFight`), kept after.
* `game/map_view.*` (`MapScreen`), `rules/map_screen.*` (layout, gate): no zoom, the whole region fits readably (a 4 m
  cell is about 4 px at 720p). Doors seen as dark diamonds, a region's exits seen named at their edge. The scenario's
  `screen` reads `map`.
* No world map tile (the user, 2026-12-18): only the explored area; the world map is plan
  [world-map](../world-map.feature.draft.opus.md).
* Unit tests: tests/unit/map_screen_test.cpp; scenarios map-screen, map-screen-indoor.

## Play-test

* `bin/game --play tests/play/map-screen.txt` (party with cartography, in Pagirys): press M: only the start area
  shows, blank parchment round it. Walk a while, press M again: the walked path is uncovered, the rest still blank.
* Walk to the bat cave (the rocks at the hill fort's west foot), enter, press M: its own map, only what was seen; come
  out, press M: the region map kept its part. The world pauses while it is open.
