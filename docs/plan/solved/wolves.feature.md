# Wolves: the first monster of this world's forests

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [animal-models](../animal-models.feature.md) first.

## Idea

Found 2026-12-20: beyond rats, bats and farm animals there is no monster of this world. The lore's first is the wolf,
the forest's hunter ([game-lore.md](../../game-lore.md#creatures)), then the vilkolakis (a later plan).

## Plan

* A wolf model (Blender 5, a skinned `.glb`, [skeletal models](../../modeling.md#skeletal-models)): clips walk, run,
  idle, `att` (a bite, a lunge), die; a hurt clip if cheap.
* `monsters.tsv` a family of three (MM's): wolf, grey wolf (bigger, darker), the pack's leader (a tint, larger). Pack
  behaviour (the monsters near it join, as now); fast, weak alone. Their sound (a growl, a howl when it notices the
  party), [nature-ambience](../nature-ambience.feature.draft.opus.md) may add the howl at night.
* Placed in Pagirys's deep forest by `monster` lines, away from the village and the early paths; a pack near the
  bog. `bin/mapcheck` clean.
* Corpse: a little gold or none (wolves carry nothing); a pelt with plan monster-loot.

## Implemented

* Three wolves in `monsters.tsv` on the wolf model of plan animal-models: wolf, grey wolf (bigger, dark), pack leader
  (largest, frost-pale). No hurt clip.
* Pack: column `pack`; when one notices the party, its calm kin within 25 m join, and it howls (once per family).
* Sounds: our own, made by `tools/audio/wolf.py`.
* Placed only by `monster` lines in the two `region.map` files, so the look or a place is easy to take back:
  Pagirys, a pair in the east (440 325), three and a grey one north-east of the bog (474 78), three, a grey one and the
  leader in the south-east corner (466 442); Kernavė, three and a grey one east of the bell (428 46), the pack that
  scattered the merchant's horses. Eitvilas in Laumkiemis warns of them.
* Save and load (F5, F9) in the middle of the fight: the dead stay dead, the others notice the party again.
* Corpse: nothing of its own; a pelt is left to a later plan.

Fights in the running game, one run each, about 30 s, a party that stands still, without bow, potions or healing:

| Pack | Party level | Result |
|---|---|---|
| the pair | 1 | won, nobody down |
| the bog's four | 4 | one down, others low |
| the bog's four | 6 | won, nobody down |
| Kernavė's four | 6 | won, nobody down |
| the leader's five | 8 | three down within 25 s |
| the leader's five | 10 | about three wolves killed, three characters down: hard |

FPS with the leader's pack in view against none (1920x1080, integrated GPU, three runs each): 150 to 153 against 171 to
176, 0.8 ms a frame more.

## Play-test

* `bin/game --play tests/play/wolves.txt`: the leader's pack 45 m ahead, a party of level 10. Walk on: they howl, all
  come fast; the fight is hard but can be won with potions and Heal.
* `bin/game --play tests/play/wolves.pair.txt`: a new party and the pair in the east: weak alone.
* Look at the wolves' coats: the grey one dark, the leader pale and largest.
