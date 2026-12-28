# Sky shows under the towers of the hill fort's gate

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size S, needs nothing first.

## Repro

`tests/scenarios/solved/training-tent.txt`, shot `gate` (tests/out/training-tent/gate.png): Pagirys, on the ramp at 124.5 132, face 35, looking up at the gate
of Ąžuolkalnis (`palisade_gate` 120.58 125.18 yaw 34.9). Found with plan training-tent, which did not change the gate or the heights.

## Expected

The towers stand on the ground or in it, from every side.

## Actual

Slivers of sky under the outer corners of both towers.

Measured 2026-12-28 from heights.png and the model:

* The model ends 6 cm above its base (`palisade_gate.md3`, lowest point), and has nothing that reaches into the ground.
* The fort's flat top ends under the towers: their outer corners stand over ground up to 0.7 m lower than the gate's middle.
* The same model stands on uneven ground elsewhere: Kernavė 293.52 386.24 up to 0.4 m, 350 240 up to 0.3 m, Medvėgalis 213.7 235 up to 0.2 m lower.
  Not looked at in the game: check them.

## Plan (the agent's, open to change)

* Fix the model, not each place: the towers' log walls (or a footing of fieldstone) go on about 1 m below the base, in the script of the village models
  (`tools/blender/models/`), so that every gate is closed on uneven ground. The way through stays free: nothing under the passage that could stick out of
  the ground there. The collision boxes stay.
* If the ramp's edge still looks cut off, level the ground under the towers with `tools/map/terrain.py`, not the ramp itself.
* Look for the same in the `palisade` pieces beside the gate and in the other gates (`castle_gate`, `kremlin_gate`, `order_gate`): report what is found, fix it here only when it
  is the same small change.
* A check so it does not come back: a unit test or a `bin/mapcheck` note for a gate whose lowest point lies above the ground at a corner of its boxes.

## Done (2026-12-28)

* Cause as measured: the gate's logs ended 5 to 10 cm above its base and the ground falls away under the towers. The low corners are
  the outer front ones (both towers) at Ąžuolkalnis, front right at Kernavė's south gate, the back left at its north one. Before the fix the
  sky showed only at Ąžuolkalnis; at Kernavė a dark gap with the shadow apart from the tower, at Medvėgalis 213.7 235 hardly anything.
* `build_palisade_gate`: five more log courses under each tower, down to 1.06 m below the base; the leaves, the beam, the walls above and the
  collision boxes as they were. No height changed on any map.
* The other gates (`castle_gate`, `kremlin_gate`, `order_gate`) all stand on level ground: nothing to fix.
* The `palisade` pieces reach 0.3 m down. Four go further over falling ground (Kernavė 244.59 267.50 by 4 cm, 256.30 240.30; Medvėgalis
  215.65 229.97, 231 216.75: each climbs a slope, its low end behind the next piece or the gate's tower): no gap seen.
* The check: `tests/unit/gate_ground_test.cpp`, every gate of the five shipped regions, each corner of its towers.

## Fixed when

* No sky under the towers in shots from the ramp's foot, half way up and from inside, at Ąžuolkalnis and at the three other places above.
* The test that names this plan fails with the old model and passes with the new one.

## Play-test

* `tests/play/gate-tower-gaps.txt`: on the ramp to Ąžuolkalnis. Walk up and look under the towers, go through, turn round inside the
  fort: the towers' logs go into the ground, no sky, no gap.
* `tests/play/gate-tower-gaps.kernave.txt`: before Kernavė's south gate, on the low side: the right tower stands in the ground too.
