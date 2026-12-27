# Vilkakalnis: the region, the burnt village and the fort full of nykštukai

Status: solved 2026-12-27 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs [nykstukai](nykstukai.feature.md), [map-stages](map-stages.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): the party's own land, east of Pagirys. First step of the arc: clear the village, then the fort on the hill. Each pays.

## Plan

* The region ([design.md](../../design.md#maps); `region_gen.py` once, then `terrain.py`): the wolf hill with its rampart, the village at its foot, a
  stream, old fields under young birches. Drawn for every stage of its plots: 7 free ones, and fixed the tent's, the dwelling's (hilltop) and the
  church's (the ruin of the burnt holy building). Edge from Pagirys `needs dukes_errand` (Locked ways) until plan [fort-steward](../fort-steward.feature.draft.opus.md) makes it the steward's
  first quest: no road without the steward and the tent (the user); days: the agent's, 5 as the nearest towns.
  Laumkiemis' woodcutters say they have cut the old road free.
* Burnt **35 years ago**: black beams, overgrown, no fresh ash. Nobody knows who did it; old people blame the Order, or lightning.
* **The village**: rats, bats, a few nykštukai. Quest one, from the steward (plan [fort-steward](../fort-steward.feature.draft.opus.md)): `kill` of these.
* **The fort**: nykštukai of all tiers, a leader in the old hall. Quest two.
* First clues of the scouts, no name: a camp fire a year or two old, a foreign buckle, a scroll "in an unknown tongue".
* The mine's mouth in the hill's side, its door from plan [vilkakalnis-mine](../vilkakalnis-mine.feature.draft.opus.md).
* Level 8 to 10 on arrival: the village easy, the fort fair. Tests: mapcheck clean, the quests; a scenario a step. Docs: design.md, where-is-x.md.

## Decided

With the user, 2026-12-27: the steward is not built yet, so this plan builds the map, the monsters and the clues; the steward's
quests (the village, the fort) come with plan [fort-steward](../fort-steward.feature.draft.opus.md). The edge from Pagirys stays locked by `dukes_errand`.

## Decided by the agent

* The steward's two quests belong to plan fort-steward (written into its draft); so the draft's "tests: the quests" are fights in scenarios here. Every enemy
  has a key (`village_*`, `fort_*`, `mine_*`) for them, as the same kinds live in all three places.
* `fixed` stands on no plot yet: the checker wants a building's row for it, and the dwelling and the church have none. The plots are there by name; plans
  fort-buildings and fort-church add the word. The tent's place (226 308) is a comment, kept free and level: a tent takes no plot.
* The leader is a headman (`nykstukas_headman`), a family of one with the fighter's model and a texture of his own; the city's chief is somebody else.
* The mine's mouth is a shut plank door without a `door` line; three nykštukai keep it.
* Before the errand is done young trees stand on the old road in Pagirys, after it stumps and stacked wood; Rimvydas and Butrimas tell of it.
* Not asked for: four wolves in the north-east, deer and a fox, forage, a second chest in a cellar of the village.
* Nobody in the texts names the strangers; the buckle and the scroll say what they look like, no more.

## As built

* `content/maps/regions/vilkakalnis/` (`region_gen.py` once, seed 41; then shaped), Pagirys' old road and its east edge (5 days, `needs dukes_errand`).
* Models: `ruins.py` (burnt hall, houses, palisade, gate, old camp fire, buckle), `tree_birch_young`; two item pictures, the headman's texture.
* `decor.py scatter` keeps off plots.
* Level 9 with plain shop gear, no healing, standing still: the village costs a few hit points and nobody falls; each group of the fort hurts, one of the two
  weak members can go down; the gate, the yard and the hall at once nearly kill a party that only stands there.
* Tests: `tests/unit/vilkakalnis_region_test.cpp`, seven scenarios `vilkakalnis-region*`.

## Play-test

* The old road at Pagirys' east edge, a party of level 9: walk east, 5 days. Over the stream to the village; clear it (should be easy). Does the place make you
  want to rebuild it?
* Up the ramp on foot to the burnt gate, the yard, the headman in the hall; his hoard has a scroll in an unknown tongue. Fair with a rest between fights? (A second
  start is at the ramp's foot: `tests/play/vilkakalnis-region.fort.txt`.)
* In the wood behind the hill (north-east, 392 80): a cold camp fire and a buckle. In the north side: the mine's shut door.
