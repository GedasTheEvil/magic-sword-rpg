# Collision boxes for placed models and monsters

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [first-person-movement](first-person-movement.feature.md) first.

## Idea

The user's word (2026-12-11, after the map-outdoor play): walking into a tree or a monster, the party goes around it,
not through it. Small things are low enough to jump over. A collision box per object, as decided in
[design.md](../../design.md#movement) (Blocking).

## Plan

* A collision box per model: a footprint (x and z half-sizes, an offset from the origin) and a height, in model space,
  turned with the placed yaw. Kept in the GL-free `world` library beside the movement's body tuning header, so the
  movement, map-check and the unit tests share it.
* Where the box comes from: a table row per model when its frame-0 extents would be wrong (a tree blocks with its
  trunk only, not its crown: the crown starts above the party's 1.8 m); without a row, from frame 0's footprint and
  height (`AnimatedModel::Footprint`, `YRange`; a monster's scaled by its size). The table: a `box` column in
  decor.tsv and monsters.tsv (`W D H [X Z]` metres, or `none`: a wall torch).
* Collision: the party's cylinder (radius 0.4 m) against each box in the plan view (circle against a turned rectangle)
  where their height ranges overlap. Slide along the box's face, as along a wall, so a glancing walk goes round.
* Height decides: a box whose top is within the step (0.5 m) of the party's feet is stepped onto; one the jump clears
  (1 m up) is jumped over, and the party can land on it; a taller one blocks. The numbers are the body's
  (first-person-movement's tuning header).
* Monsters block while alive (their box moves with them once they move, plan of the monster AI); a dead body does not.
  Monsters against the party and each other: the monster AI plan, not this one.
* Only boxes near the party are tested (a grid of the region's cells, or all of them: a region holds a few hundred).
* The test region gets a few low things to jump (a stump, a rock, a fence piece: new decor models, `trees.py` style).
  Done as `tools/blender/models/field.py`: stump (0.65 m), flat rock (0.35 m, stepped onto), boulder (0.6 m), standing
  stone (2.2 m, blocks), fence (0.9 m), east of the start.
* Added while implementing: a monster's box is never stood on (a wall up to its top, however low; jumped over below
  the jump's top), so the party does not climb onto a rat.
* `tools/map/render.py` draws the boxes (a `--boxes` flag) so a map review shows what blocks.
* Unit tests: circle against a turned box, sliding along a face, step up onto a low box, jump over a 0.8 m box, blocked
  by a 2 m one, a tree's trunk blocks while its crown does not, a dead monster lets the party through.

## Play-test

Command: `bin/game --map content/maps/test-region` (the field decor is just ahead of the start).

* Walk into an oak and a pine: the party stops at the trunk and slides round it; walk under a crown's edge.
* Walk into the rats and the mummy: they block; walk at them at an angle: the party slides past.
* Jump over the stump, the boulder and the fence; walk onto the flat rock; the standing stone cannot be jumped.
