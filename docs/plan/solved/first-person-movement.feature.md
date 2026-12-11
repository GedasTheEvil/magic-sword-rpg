# Party movement with collision on terrain and in indoor maps

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [map-indoor](map-indoor.feature.md) first.

## Idea

The bootstrap camera flies over a flat grid. The party walks: it follows the terrain height, cannot climb slopes too
steep, collides with walls and placed models, and swims or stops at deep water. MM6-8 move smoothly (not on a grid),
turn with keys or the mouse, and jump.

## Plan

* Smooth movement, decided ([design.md](../../design.md#movement)). The body and its limits are decided too
  ([design.md](../../design.md#maps), The body): one cylinder, radius 0.4 m, height 1.8 m, eyes at 1.6 m, step 0.5 m,
  slope 40 degrees, jump 1 m up and 3 m across, fall damage from 6 m. They go in one tuning header in the GL-free
  library, which map-check reads too.
* Collision against the terrain, sector walls, floors and ceilings (rooms over rooms). Placed models and monsters:
  plan [object-collision](../object-collision.feature.draft.opus.md), after this one.
* Walk, run, strafe, turn, look up and down, jump; speeds in the tuning header.
* Footstep sounds by the surface kind under the party.
* The two camera modes ([design.md](../../design.md#movement)): free look and fixed with a mouse pointer, a key switches.
* Unit tests of the movement rules on small maps.

## Done

* `src/world/body.h` (the numbers), `src/world/movement.*` (`moveBody` over an `OutdoorGround` or `IndoorGround`),
  18 unit tests (`tests/unit/movement_test.cpp`, one walks the test dungeon). Footsteps: `tools/audio/footsteps.py`.
* Water: wade up to 1 m, deeper stops the party (design.md, Movement). Fall damage: the fall's height is reported
  and logged; the damage comes with plan party-stats. `bin/game --no-sound` (and `--shot`) is silent.

## Play-test

* `bin/game --map content/maps/test-region`: walk up a hill (the view follows the ground), into the lake until it
  stops you (footsteps splash), and at a steep slope that you cannot climb; Shift runs, Space jumps.
* `bin/game --map content/maps/test-dungeon`: walk into a wall at an angle (you slide along), up the stairs east of
  the hall to the gallery, off its edge (a landing thump), down the ramp west of the entry into the crypt.
* Tab switches free look (the mouse turns the view) and the fixed camera (pointer; right button held looks); Page Up
  and Page Down look, End looks ahead. Footsteps sound different on grass, road, sand and stone.
