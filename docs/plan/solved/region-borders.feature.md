# Land past a region's edge: no cliff, the travel prompt comes sooner

Status: solved 2026-12-29 (play-tested by the user). Was: implemented 2026-12-29, waiting for the user's play-test. Was: draft 2026-12-29, size M, needs nothing first.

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
  line when the party reaches it, once per approach as the prompt: "We don't want to go there." The same text for both, no
  hint at a locked edge's reason (the user, 2026-12-29).
* The minimap and the map page keep showing the region as it is, nothing of the borderland. Check that the outer strip can
  still be explored (`seenAt`), the map page's exits read its outermost cells.
* docs/design/travel.md: the 0.6 m, 3 m and 2 m there are from the limit; glossary: borderland, walk limit.

Tests: unit tests for the mirror (no step at an edge or corner), the limit, prompt and arrival, an old save's position.
Scenario shots at an edge of each region, one at a river (Kernavė south), one from a hill (Medvėgalis), one at dusk.

## As built

* The mirror did show: the castle mounds near Kernavė's and Medvėgalis' edges had twins. So mirrored ground above the edges'
  mean height sinks with distance (from 40 m, at 180 m 15 % is left); hollows and river beds stay, rivers run on.
* `WALK_INSET` is in region.h (not `Links::`): the ground, the monsters and the walkers use it, below links.h.
* One map did change: Kernavė's `heights.png`, 102 samples. The Šventupė's wading shelf at the west and east edges, there for
  the arrivals, had to reach the new arrival line 10 m in.
* Monsters' places are not saved, only the fallen ones': those, and the party, are moved in at load.
* Past 64 m from the edge the cells are 8 m and cast no shadow; from 512 m the skirt, cells of 64 m, to 1024 m.
* Frame times, AMD Radeon (renoir), 1920 x 1080, offscreen, noon, one run each (HEAD against this): Vilkakalnis' forest edge
  167 -> 108 FPS (GPU 5.6 -> 10.5 ms: the mirrored trees and their shadows; the ground 286k -> 192k triangles by the culling),
  `forest` 118 -> 101. This alone: village 92, hills 92, mill 137, medvegalis 102, belozersk 94, ritterburg 85, night 84,
  mist 90. The slowest 5 % of frames: 14 to 16.6 ms.

## Play-test

* Kernavė, walk south along the river: land, river and trees go on into the haze; no cliff, no bare sky below the horizon.
* The travel prompt comes about ten steps before the old edge; say no, turn round, come back: it asks again.
* Say yes: you arrive in Pagirys facing away from the edge; turn round, land goes on there too.
* An edge with no neighbour (Pagirys south): you stop, and a line says "We don't want to go there."
