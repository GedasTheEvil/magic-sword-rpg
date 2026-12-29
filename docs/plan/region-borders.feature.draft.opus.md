# Land past a region's edge: no cliff, the travel prompt comes sooner

Status: draft 2026-12-29, size M, needs nothing first.

## Idea

The user: "To travel, you go to the edge of the map, which looks like a cliff. We should have some filler around it, so it
looks more like a continuous map. I am in favor of shrinking the walkable area a bit, so that the travel notification
comes 10 steps sooner or something."

Cause: `TerrainView::build` meshes only the region's own cells (256 x 256 of 2 m). Past them is nothing: the sky's
horizon colour, with the water plane ending 2 m out (`drawWater`, `MARGIN`). The party walks up to its body's radius from it
(`OutdoorGround::footing`, `pushOut`). See it: `--map content/maps/regions/kernave --at 296 508 --yaw 180`.

## Plan

Two parts; the first removes the cliff, the second keeps the party off the seam.

**Borderland (drawn only)**

* Past the edge the region is mirrored: heights and surfaces of cell -1 are cell 0's, -2 are 1's, and so on; the corners
  mirror both ways. Heights meet at the edge without a step, roads and rivers run on, no map needs new files. Not the
  neighbour's real ground: it lies 5 to 7 days away and its heights would not meet ours.
* As a GL-free function beside `Region` (mirrored height and surface at any x, z), unit-tested. `Region::heightAt` keeps
  clamping: the rules (movement, monsters, mapcheck) never see the borderland.
* Reach: the haze starts at 120 m by day and hides 98.5 % only at the far clip, 1000 m (`Z_FAR`, `HAZE_AT_FAR`). So one
  mirrored width (512 m), coarser with distance (2 m cells near the edge, 8 m or more farther out, no cracks between them),
  then a plain skirt to the far clip.
* Water: the plane goes on to the far clip too.
* Trees: the region's trees and bushes (`tree_*`, `bush_*`) mirrored within about 100 m of the edge; no buildings, people,
  chests or monsters, no collision, never clickable, never named by a look. Terrain and trees out there cast no shadow
  beyond the cascades' present range.
* Cost: `TerrainView::draw` draws every chunk today, no culling. Cull chunks by the view frustum first (each has its
  bounding sphere), else the added ground is paid in full. `make bench` before and after, numbers here; no outdoor spot
  under 60 FPS.

**Walk limit**

* One constant, `Links::WALK_INSET` = 8 m (about ten steps): the party's ground ends that far inside the region on all four
  sides, neighbour or not. The PNGs and maps stay as they are; the outer 8 m become scenery.
* All of these measure from the limit, not from the region's edge: `OutdoorGround::footing` and `pushOut`, `edgeAt` and
  `EdgeWatch` (`EDGE_REACH`, `EDGE_REARM`), `arrivalIn` (2 m inside the limit, so 10 m from the edge), mapcheck's arrivals
  and reach. Monsters and walkers (`EDGE` in monsters.cpp, walkers.cpp) keep inside it too, so none stands where the party
  can't reach it.
* mapcheck: an error for a door, chest, item, monster, walker, forage or start past the limit. A first look at the six maps
  found only decor and river sounds within 16 m of an edge (walkers' paths not looked at).
* Old saves: a party or monster saved past the limit is moved in to it at load, with no travel prompt on the first frame.
* An edge with no neighbour, or a locked one (`needs`): the land now goes on, so a silent stop feels like a bug. A message
  line when the party reaches it, once per approach as the prompt: "The road doesn't lead further this way." (proposed
  text).
* The minimap and the map page keep showing the region as it is, nothing of the borderland. Check that the outer strip can
  still be explored (`seenAt`), the map page's exits read its outermost cells.
* docs/design/travel.md: the 0.6 m, 3 m and 2 m there are from the limit; glossary: borderland, walk limit.

Tests: unit tests for the mirror (no step at an edge or corner), the limit, prompt and arrival, an old save's position.
Scenario shots at an edge of each region, one at a river (Kernavė south), one from a hill (Medvėgalis), one at dusk.

## Open

* The mirror shows if something striking stands near an edge (a lone hill, a bend of the river). Look at the shots; if it
  does, blend the mirrored heights towards the edge's mean with distance.
* The message at a closed edge: its text, and whether a locked edge should hint at the reason.

## Play-test

* Kernavė, walk south along the river: land, river and trees go on into the haze; no cliff, no bare sky below the horizon.
* The travel prompt comes about ten steps before the old edge; say no, turn round, come back: it asks again.
* Say yes: you arrive in Pagirys facing away from the edge; turn round, land goes on there too.
* An edge with no neighbour (Pagirys south): you stop, and a line says why.
