# Party movement with collision on terrain and in indoor maps

Status: draft 2026-12-11, size M, needs [map-indoor](map-indoor.feature.draft.opus.md) first.

## Idea

The bootstrap camera flies over a flat grid. The party walks: it follows the terrain height, cannot climb slopes too
steep, collides with walls and placed models, and swims or stops at deep water. MM6-8 move smoothly (not on a grid),
turn with keys or the mouse, and jump.

## Plan

* Smooth movement, decided ([design.md](../design.md#movement)). The body and its limits are decided too
  ([design.md](../design.md#maps), The body): one cylinder, radius 0.4 m, height 1.8 m, eyes at 1.6 m, step 0.5 m,
  slope 40 degrees, jump 1 m up and 3 m across, fall damage from 6 m. They go in one tuning header in the GL-free
  library, which map-check reads too.
* Collision against the terrain, sector walls, floors and ceilings (rooms over rooms). Placed models and monsters:
  plan [object-collision](object-collision.feature.draft.opus.md), after this one.
* Walk, run, strafe, turn, look up and down, jump; speeds in the tuning header.
* Footstep sounds by the surface kind under the party.
* The two camera modes ([design.md](../design.md#movement)): free look and fixed with a mouse pointer, a key switches.
* Unit tests of the movement rules on small maps.

## Play-test

* `bin/game --map content/maps/test-region`: walk up a hill and into a wall; the view follows the ground, the wall
  stops the party.
