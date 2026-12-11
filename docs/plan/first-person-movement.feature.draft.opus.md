# Party movement with collision on terrain and in indoor maps

Status: draft 2026-12-11, size M, needs [map-format](map-format.feature.draft.opus.md) first.

## Idea

The bootstrap camera flies over a flat grid. The party walks: it follows the terrain height, cannot climb slopes too
steep, collides with walls and placed models, and swims or stops at deep water. MM6-8 move smoothly (not on a grid),
turn with keys or the mouse, and jump.

## Plan

* Decide smooth vs grid step (open question in [design.md](../design.md#open-questions)).
* The party as one body (a cylinder) in the GL-free sim; collision against the map's geometry.
* Walk, run, strafe, turn, look up and down, jump; speeds in a tuning header.
* Unit tests of the movement rules on small maps.

## Play-test

* `bin/game --map content/maps/test-region`: walk up a hill and into a wall; the view follows the ground, the wall
  stops the party.
