# Kernavė: the ramp to the duke's castle is too steep to walk at its top

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-27, size S, needs nothing first.

Found 2026-12-27 by the scenario command `go` (plan scenario-goto).

## Repro

1. A scenario: `map kernave`, `at 270 275`, `face 45`, `go 230 232` (or `go door duke_hall`).

## Expected

The party walks up the ramp, through the gate, to the duke's hall: the main quest's letter goes there.

## Actual

"No way leads there", the nearest place is about 237.5 238.5. By hand too: `walk forward` from the ramp at yaw 15, 30, 40, 45, 50, 60 and 75
is blocked, at 237.0 238.2 on the middle line. The ramp climbs at 23 degrees, but its last two metres, x 236 to 238, rise from 27.6 to 29.2 m
and more: over the 40 degrees a body walks up (`MAX_SLOPE_DEG`). The heights there are as kernave-city made them. Not tested: a running jump
(X); the user got up in the play-test of kernave-duke, maybe that way. The old scenarios of the castle start inside the gate.

## Fixed when

* `tools/map/terrain.py`: the ramp's top eased into the hill's flat top (29.8 m), the gate and the guards' places as they are.
* A test that names the plan fails before the fix and passes after it: a way on the walk grid from the ramp's foot to the hall's door.
* The other hill forts' and towns' ramps with a door or a person on top get the same test.

## Decided by the agent

* Edits (also noted in the region.map header): `terrain.py kernave lower 233.5 237.5 6 0.8`, `raise 238 242 6 0.6`, `raise 243 247 8 0.7`.
  The flat top's edge dips up to 0.75 m in the last metres before the gate, the ramp's upper half rises up to 0.7 m; a lane about 4.5 m wide is now
  30 to 38 degrees at its steepest (was 41 to 46). The ground under the gate and the palisade is unchanged, under one guard 1 cm lower.
* The test for the other ramps covers more than asked: on every region in `content/maps/regions/` (new ones too) a way on the walk grid from the
  start to every door and every person. On the old heights only the duke's castle failed (its two doors, its four guards); no other ramp needed a fix.
* It takes the boxes of `decor.tsv`; decor whose box comes from its model's frame is not a wall in it.
* A second test holds forward from the ramp's foot with the party's own movement: up and through the gate, no jump.
* The scenario `kernave-castle-ramp` does the repro: `go door duke_hall` from the foot, and in.

## Play-test

* `bin/game --play tests/play/kernave-castle-ramp.txt`: at the ramp's foot, looking up at the castle. Hold W: the party walks up, between the two
  Leitis and through the gate into the yard, without a jump and without stopping.
* The ramp's top before the gate: a smooth rise, no step, no hole; the gate, the palisade and the guards stand on the ground.
* Walk down again, and up along the ramp's left and right side: the top lets you in there too.
