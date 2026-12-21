# Slavic faces: portraits for Slavic characters

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs first: [baltic-faces](baltic-faces.feature.md) (the peoples' look as data, the `people` column, the picker order).

## Idea

From the user (2026-12-17): faces per people, as for the Balts. A Hunter is Slavic, a Fighter may be (design.md
Classes). Neighbours of the Balts to the east and south; in reality the two look much alike, so the difference is
subtle and comes from a few face targets, hair, and above all clothes. Our own faces: no copying of any real person
or game.

## Plan

* `PEOPLES["slavic"]` in `doll_body.py` (baltic-faces' format): the Baltic race mix or close to it; face targets
  leaning to a broader, rounder face, wide cheekbones, a shorter nose with a softer, wider tip, a fuller lower face;
  lips still thin to medium (never the old full ones).
* 4 portraits, 2 men and 2 women (one young, one grown each; a beard on one man), hair from light brown to dark
  brown, eyes grey, blue or brown. Clothes: Slavic cut and colour (embroidered collar and cuffs, red on linen, a
  belt), distinct from the Balts' plain white. Paper-doll figure each, 7 expressions, `portraits.tsv` rows
  `people=slavic`.
* Picker: a Slavic character sees them first (baltic-faces' order). The default party has no Slav: no change there.
* Outputs: their portraits and paper-doll figures; villagers or walkers of this people when there are any (a Slavic trader, say): avatar and 3D model from the same `PEOPLES` entry.
* design.md **Looks of the peoples** (baltic-faces' section): the Slavic row (face, colouring, dress).

## Play-test

* `bin/game --play tests/play/slavic-faces.txt`, make a Hunter: its first portraits are the four Slavic ones, rounder
  and broader than the Baltic, in linen with a red standing collar; not a caricature.
* A Fighter set to Slavic: the same. Accept and open its character screen (I): the red collar, cuffs and belt.
