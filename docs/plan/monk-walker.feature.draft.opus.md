# A monk of the Order walks Kernavė's Germanic district

Status: draft 2026-12-22, size S, needs nothing first.

## Idea

The user, 2026-12-22: a walker for the Order, a monk; "not sure about an existing order, or we make it up".

The agent's pick, open to change: the Order the game has already, our own (no real order's name or badge), with its
own mark: an upright cross, its foot longer, in a ring ([design.md](../design.md#looks-of-the-peoples)). No second
order.

## Look

* A man of about 35, a Germanic face, red-brown hair, tonsured, clean-shaven, lean.
* A long dark grey-brown wool habit to the ankles, the cowl down on the shoulders, the Order's mark in white on the
  chest, a rope belt with hanging ends, plain leather shoes. Hands free, no weapon.
* Not to be taken for Brother Anselm (brown habit, hood) or Father Dietmar (about 60, grey, hood).

## Plan

* A `villagers.py` ROSTER entry and its walker model by `villager.py` (skinned `.glb`, the clips every walker has):
  `monk_1`, group `germanic`, named for the look so other monks can share it. The habit, the cowl, the mark and the
  tonsure exist (`habit`, `mark`, `hair_style="tonsure"`; plan [germanic-faces](solved/germanic-faces.feature.md)),
  so far only on portraits and doll figures: check the walk clip under the long robe (no legs through it) and the
  tonsure with the walkers' card hair. New: the rope belt.
* An `npcs.tsv` row: a Germanic name of our own, role "a monk", speaks Germanic, Latin and the Olden tongue; portrait;
  a talk file with a few topics (the Order, Ritterburg, the church). No teaching: walkers can be killed.
* A `walker` line in Kernavė: a path or a small radius by the church, clear of Jost's and Mechtild's.
* Later, not here: the same model in Ritterburg (plans [order-town](order-town.feature.draft.opus.md),
  [order-commander](order-commander.feature.draft.opus.md)).
* design.md: the walker, his look.

## Play-test

* A play script by Kernavė's church: the monk walks, the robe moves with the legs, the mark on the chest, the tonsure.
* Talk to him: the portrait matches, his topics.
