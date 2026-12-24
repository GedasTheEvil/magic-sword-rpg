# Black faces on the terem, one wood for two on the church

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6) and in the lanes' notes. No decision of the user is needed.

## Repro

1. Belozersk, `at 298 192`, `face 340`, `look 15`: the terem's porch and gallery gables.
2. Kernavė's wooden church: the beams of its porch and tower. The pirtis (334,177) from close by, along the ridge.

## Expected

Every face shows its material, lit as its neighbours.

## Actual

* Pure black patches: a strip under the right edge of both barrel gables (the blue one and the brown one), the sides of the
  red suns' rays, small triangles along the shingles behind the gables' rims. Seen from the door every party uses.
* `village.py`: the church's `tarred` wood and planks give two materials one name; the second overwrites the first.
* The pirtis: a dashed dark line along the ridge.

## Plan

* The causes are likely known ones: thin parts whose UV island is under a texel wide bake black (`kremlin.py` raised this one
  building to 2048 px for it; modeling.md names the cure: `raised` and `carved` parts unwrapped as one island), and
  faces hidden inside another part. Use `carved` for the suns and the gables' rims; turn or drop the hidden faces.
* A check in the model build (or `tools/media_check.py`): the share of a model's surface whose texels are pure black, an
  error above a small limit, run over every building: it finds the others too.
* Two names for the church's two materials; bake both buildings again and look at them before and after.

## Fixed when

* The check, with a test that names the plan, fails on the old `kremlin_terem` and passes on the new one.

## As built

* One cause for all: the bake paints a texel only where a face covers its middle, so a UV island under a texel wide got none.
  `common.fill_black` in `bake_texture` gives such texels their material's mean colour; so neither `carved` suns nor new
  UVs were needed, every model stays as it was.
* The check `tools/black_texels.py` (`make check`; test `tools/black_texels_test.py`) found 23 models: the terem 8.9 m2, the
  duke's hall 4.9, the Guild of Body 3.3, others under 1.4. The old `kremlin_terem` fails, the new passes. Limits: 0.02 % of the
  surface or 0.02 m2. Left out: brazier and torch, baked long ago with black insides.
* In all of them only texels that were pure black changed (compared pixel by pixel), but for the wooden church: its level
  beams have their own wood now (`tarred_planks_*` is the planks' name), so its texture, normal and detail map are new. The
  Guild of Mind shared the fault; its look was approved, so its beams keep the planks' material on purpose.
  `materials()` refuses two of one name.
* The dashed line on the pirtis' ridge is no black face: the far side of the ridge roll, in the shade, shows a pixel high over
  its lit top. Left.

## Play-test

* `tests/play/building-black-faces.txt`, in the kremlin's yard: no black patches on the terem from the gate, the door and
  the side.
* Kernavė's church: beams and planks can be told apart.
* `tests/play/building-black-faces.church.txt` starts south of the church.
