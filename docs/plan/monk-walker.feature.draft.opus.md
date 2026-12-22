# Monks of the Order walk Ritterburg, by the church

Status: draft 2026-12-22, size M, needs [order-town](order-town.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22: a walker for the Order, a monk; "not sure about an existing order, or we make it up".

The agent's pick, open to change: the Order the game has already, our own (no real order's name or badge), with its
own mark: an upright cross, its foot longer, in a ring ([design.md](../design.md#looks-of-the-peoples)). No second
order.

The place (the user, 2026-12-22): Ritterburg, near the church; not Kernavė.

Several monks (the user, 2026-12-22): each with his own name, not all of one rank.

## Look

* The first monk: a man of about 35, a Germanic face, red-brown hair, tonsured, clean-shaven, lean.
* A long dark grey-brown wool habit to the ankles, the cowl down on the shoulders, the Order's mark in white on the
  chest, a rope belt with hanging ends, plain leather shoes. Hands free, no weapon.
* The second (the agent's pick: a novice, about 20): blonde, not tonsured yet, the same habit without the mark.
* Not to be taken for Brother Anselm (brown habit, hood) or Father Dietmar (about 60, grey, hood).

## Plan

* Two `villagers.py` ROSTER entries and their walker models by `villager.py` (skinned `.glb`, the clips every walker has):
  `monk_1` and `monk_2`, group `germanic`, named for the look so other monks can share them. The habit, the cowl, the mark and the
  tonsure exist (`habit`, `mark`, `hair_style="tonsure"`; plan [germanic-faces](solved/germanic-faces.feature.md)),
  so far only on portraits and doll figures: check the walk clip under the long robe (no legs through it) and the
  tonsure with the walkers' card hair. New: the rope belt.
* An `npcs.tsv` row each: a Germanic name of his own, his rank as the role ("a monk", "a novice"), a portrait, a talk
  file with a few topics (the Order, Ritterburg, the church, his work). The monk speaks Germanic, Latin and the Olden
  tongue, the novice Germanic and the Olden tongue. No teaching: walkers can be killed.
* A `walker` line each in Ritterburg's `region.map`: a path or a small radius near the stone church, clear of its door.
* Plan [order-commander](order-commander.feature.draft.opus.md) has a monk of its own, and plan
  [fort-church](fort-church.feature.draft.opus.md) the prior, the monks' head: other people, other names and ranks;
  they may share the models.
* design.md: the walkers, their look.

## Play-test

* A play script by Ritterburg's church: both monks walk, the robes move with the legs; the mark and the tonsure on
  the first, neither on the novice.
* Talk to each: his own name, rank, portrait and topics.
