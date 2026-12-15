# Map screen: the current area, as far as the party has seen it

Status: draft 2026-12-15, size M, needs [cartography](cartography.feature.draft.opus.md) first.

## Idea

From the user (2026-12-15): a map screen of the current area (the outdoor region or the indoor map the party is in),
showing only the parts the party has visited. Needs cartography: the same knowledge gate as the world map.

## Plan

* Explored cells per map: a grid over the region or indoor map (minimap cell size or coarser, implementer's choice),
  a cell marked once the party came within a sight radius of it (a few tens of metres outdoors, less indoors; walls
  need not block it). GL-free, in `src/world/` next to `minimap.*`; kept per map for the whole game (leaving and
  coming back keeps it).
* The screen: a full screen as plan [full-screen-screens](solved/full-screen-screens.feature.md) makes them, north up,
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

## Play-test

* `bin/game --play tests/play/map-screen.txt` (party with cartography, in Pagirys): press M: only the start area
  shows. Walk a while, press M again: the walked path is uncovered, the rest still blank.
* Enter a building or cave, press M: its own map, only what was seen; come out: the region map kept its part.
