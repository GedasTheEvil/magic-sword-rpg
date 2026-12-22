# A monk of the Order walks Ritterburg, by the church

Status: draft 2026-12-22, size S, needs [order-town](order-town.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22: a walker for the Order, a monk; "not sure about an existing order, or we make it up".

The agent's pick, open to change: the Order the game has already, our own (no real order's name or badge), with its
own mark: an upright cross, its foot longer, in a ring ([design.md](../design.md#looks-of-the-peoples)). No second
order.

The place (the user, 2026-12-22): Ritterburg, near the church; not Kernavė.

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
* A `walker` line in Ritterburg's `region.map`: a path or a small radius near the stone church, clear of its door.
* Plan [order-commander](order-commander.feature.draft.opus.md) lists a monk too (Latin and the Olden tongue): this
  walker is that monk, one person; whichever plan comes second does not add another.
* design.md: the walker, his look.

## Play-test

* A play script by Ritterburg's church: the monk walks, the robe moves with the legs, the mark on the chest, the tonsure.
* Talk to him: the portrait matches, his topics.
