# The party passes through a wall between sectors that do not join

Status: draft 2026-12-11, size S, needs nothing first.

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

## Play-test

* `bin/game --map content/maps/test-dungeon --at 11 9.7 --yaw 270`: walk east into the hall's east wall; it stops you
  (the steps are behind it).
