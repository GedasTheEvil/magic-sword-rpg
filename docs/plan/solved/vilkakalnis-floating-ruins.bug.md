# Vilkakalnis: burnt ruins stand half in the air on slopes

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-27, size S, needs nothing first.

The user, 2026-12-27, in the play-test of [vilkakalnis-region](vilkakalnis-region.feature.md): "some ruins are half-floating in the air".

## Repro

1. Vilkakalnis, the house beside the foot of the ramp (276 246), the palisade stretches at 389 195 and 221 250.

## Expected

A ruin stands on its ground, or is sunk into it.

## Actual

A decor model stands at the height of the ground at its middle; on a slope its low end hangs in the air: the house by the ramp by 4.1 m, two
stretches of palisade by 1.8 m, one by 0.9 m, six village houses by 0.25 to 0.6 m. The models reach only 0.2 m into the ground.

## Fixed when

* The ground under the village's houses, its gate and the fallen parts of the fort's gate is level (`terrain.py flatten`), the house by the ramp stands on level ground at 268 240.
* The stretches of palisade that hung lie along the slope (moved up to 3 m, two yard fences up to 6 m).
* Stakes and posts reach 0.6 m into the ground (`DEEP`, `tools/blender/models/ruins.py`).
* The palisade's moss pads are mounds that reach as deep; the low stretch's loose stake, straight on a slope, is gone.
* `tests/unit/vilkakalnis_region_test.cpp`, "no burnt ruin of Vilkakalnis hangs in the air": fails before, passes after.

## Play-test

* `bin/game --play tests/play/vilkakalnis-floating-ruins.txt`: in the village, by the house at the ramp's foot. Walk round it and the other houses: nothing hangs in the air.
* Up the ramp and along the palisade, inside and outside: the stakes stand in the ground.
