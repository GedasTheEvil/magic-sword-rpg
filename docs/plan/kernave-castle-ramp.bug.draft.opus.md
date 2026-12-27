# Kernavė: the ramp to the duke's castle is too steep to walk at its top

Status: draft 2026-12-27, size S, needs nothing first.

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

## Play-test

* `bin/game --play tests/play/kernave-castle-ramp.txt`: at the ramp's foot. Hold W: the party walks up through the gate without a jump.
