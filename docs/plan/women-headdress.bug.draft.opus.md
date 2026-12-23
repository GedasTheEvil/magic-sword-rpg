# Headscarves look like helmets, the Germanic veil has holes, the Slavic collar is a blob

Status: draft 2026-12-24, size M, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6). No decision of the user is needed.

## Repro

1. Ritterburg, `at 258 268`, `face 90`: Ottilie (`german_woman_1`) from close by. Mechtild in Kernavė has the same model.
2. The portraits of Dobrava, Milena, Daugailė and Butvilė (scarf); Zlata, Milava and Dobrava (collar); Daugailė's age.

## Expected

* A veil that covers the hair from every side, whole while she walks.
* A headscarf of thin linen: folds from the brow to a knot or tails at the nape, the hair hidden or a line of it at
  the brow. In MM's portraits a scarf is cloth at first sight.
* A Slavic collar: an embroidered standing band and a slit, lying on the shirt.
* Daugailė about 60 and Dobrava about 45, as their infos and roles say.

## Actual

* The veil shows brown holes in the crown and the neck: the hair cards or the scalp stand out through it (the walker's
  reduced mesh; `veil_parts`, `villager.py`).
* The scarf is a smooth thick shell like a helmet, with lumps of hair coils under its rim (`paper_doll.py`, gear
  `scarf`: `scalp` plus a few ellipsoids).
* The collar is a flat red patch in the middle of the throat (`collar`, `standing_collar`).
* Smooth young faces on old women.

## Plan

* Gear `scarf`: a cloth draped over the head form with real folds (a simulated or sculpted sheet), thin at the edge, two
  ways of tying: at the nape (Balts, a married woman's) and under the chin (Slavs). Hair under it is left out, not covered.
* `veil`: no hair cards under it, in the portrait and in the walker; grown outward after the walker's mesh is reduced.
* The collar follows the shirt's neckline as a band all round.
* Age: MPFB's age and the skin's wrinkles for women over 50.
* All with these gears rendered again (`villagers.py`: grep `headgear="scarf"`, `"veil"`, `collar=`), walkers and portraits;
  the pictures looked at side by side, before and after. Portraits of the party that share the parts too.
* Small ones of the same kind, if time is left: the Order's mark on Konrad's chest lies below the picture; Sieghard looks
  like Konrad (another beard and face); the Leitis are 1.55 m tall (size x 1.22, their spear counts in it).

## Fixed when

* A check that names the plan fails before and passes after: no hair part under a covering headgear in the exported
  `german_woman_1.glb` (a unit test over the parts, or the exporter's own check with a test).

## Play-test

* `tests/play/women-headdress.txt`, beside Ottilie: walk round her, no holes from any side, also while she walks.
* Talk to Dobrava, Milena, Daugailė and Butvilė: a scarf is cloth, the older women look their age.
