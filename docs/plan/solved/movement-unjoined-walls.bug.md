# The party passes through a wall between sectors that do not join

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size S, needs nothing first.

Found by the map check (plan map-check): `bin/mapcheck -v content/maps/test-dungeon` notes a jump from the gallery
(9.5,3.9, height 4) to step6 (12.1,6.6, height 2.4), through hall_open's east wall.

## Repro

1. An indoor map: `sector a floor 0 ceil 3 poly 0,0 4,0 4,4 0,4` and `sector b floor 0.4 ceil 3 poly 4,0 8,0 8,4 4,4
   4,2`: a's east edge and b's west edges lie on one line but share no end points, so they do not join (design.md,
   Indoor details) and the mesh draws a wall on both sides (`wallPieces`).
2. Walk from a east into the wall. Or in test-dungeon: walk from hall_open east at z 9.7 into its east wall (step1
   behind it), or jump from the gallery's east end towards the steps.

## Expected

The wall stops the party: an edge that joins no sector is a wall, whatever lies behind it.

## Actual

`IndoorGround::pushOut` (src/world/movement.cpp) takes an edge for a wall only when its far side has no footing; b's
floor is within a step behind a's east edge, so the party walks through the drawn wall onto b (in test-dungeon onto
step1 from the hall, and onto the steps by a jump from the gallery).

## Fixed when

* A test that names the plan fails before the fix and passes after it.
* The far side counts only through an edge that joins (the same end points the other way round, an opening between
  their heights, as `wallPieces` cuts it); `bin/mapcheck -v content/maps/test-dungeon` no longer notes the gallery
  jump.

## Fix

`IndoorGround::pushOut` takes sector s's edge for the body only when the body is in s on its near side (inside it in
plan, its floor within reach, its ceiling above the feet: not the gallery over the hall), and looks for room on the far
side only in the sectors that join the edge (`Sector::joinsAt`, now shared by the mesh's `wallPieces` and the movers).
An edge that joins nothing is a wall, whatever floor lies behind it. The same rule rounds the wall's corners where two
sectors meet beside them (the old one let the body clip a corner by up to its radius, through the far sector's floor).

`bin/mapcheck -v content/maps/test-dungeon` no longer notes the gallery jump; its "places only by a jump" note now
counts 42 places, mostly a grid row offset by a hair on a sector boundary (a jump from the doorway's line lands 0.02 m
inside the next sector), and the brazier's top, reached by a jump from the gallery. A note, not a warning.

Not fixed here, another cause: a door, switch or mover face is used within 2.5 m of its line and on its side
(`doorInReach`, src/world/links.cpp), with no check that a wall stands between the party and it (a door in the next
room, 2 m away through a wall, is in reach). Needs a line-of-reach test against the map's wall pieces; its own plan.

## Play-test

`bin/game --map content/maps/test-dungeon --at 11 9.7 --yaw 270`

* Walk east into the hall's east wall: it stops you (the steps are behind it); turn left and slide along it.
* Go round the corner south-east into the stair foot and up the steps to the gallery: the way still works.
* From the gallery's east end, a running jump south-east towards the steps: you land in the hall against its wall.
* Walk through the corridor and the doorways: corners round you off, no snag in an opening.
