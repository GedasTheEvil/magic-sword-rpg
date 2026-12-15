# Foraging: mushrooms, berries and herbs picked in the region

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-13, size M, needs first: [village-map](village-map.feature.md).

## Idea

The village's people forage, and so does the party: reagents ([game-lore.md](../../game-lore.md#reagents-proposal),
[design.md](../../design.md#alchemy)) grow in the region and are picked into the inventory. The first quests ask for
them (plan village-quests); alchemy uses them later.

## Plan

* Reagent items (items tables): chanterelle, bilberry, lingonberry, St John's wort, wormwood, linden blossom, fly
  agaric; 1 x 1 cells, inventory pictures, a value; no effect yet (alchemy is its own plan).
* Pickable things in a region: a map line (e.g. `forage chanterelle X Z [count N radius R]`), drawn as small decor
  models (a mushroom cluster, a berry bush, a herb clump), picked with the use key or a click within reach: the item
  goes to the active character's grid (or the next with room), the message line says it, the plant is gone.
* Regrowth: picked spots stay picked for now (time and regrowth wait for open question 2, time).
* Placed in the village region (Pagirys): chanterelles and fly agaric in the forest, bilberries and lingonberries at
  the bog's edge, St John's wort and wormwood by the fields, linden blossom on the village's lindens.
* Unit tests: the map line's parse and errors, picking (to whom, a full party).

## Done

* Reagents: the four had, wormwood, linden blossom, fly agaric added; reagents.tsv's `plant` names a decor row
  `plant_<id>` (`tools/blender/models/forage.py`: 7 plants and 7 lying items, the inventory pictures from them).
* `forage ITEM X Z [count N] [radius R]` (region.h, `forageSpread`), checked against the tables (a reagent with a
  plant) and by mapcheck (each spot within reach of where the party walks).
* Picking (src/rules/forage.h, the use key, a click on it, the hint "Chanterelles: Space to pick"); picked spots per
  map for the session; the scenario field `plants`.
* Pagirys: 17 lines, 47 spots (10 chanterelles, 10 bilberries).
* Unit tests: tests/unit/forage_test.cpp, map_check_test.cpp; scenario tests/scenarios/solved/foraging.txt.
* Not done: the Foraging skill does nothing yet (asked of the user: a skill with an effect, or a knowledge).

## Play-test

`bin/game --play tests/play/foraging.txt` (the forest east of the river):

* Chanterelles under the pines ahead: walk up to one, the hint says "Chanterelles: Space to pick"; Space picks it.
* The plant is gone; the message names who got it; the item is in that character's grid (I), its name on right-click.
* A click on a plant within reach picks it; farther the message says it is too far.
* North a few steps: fly agarics, then the bog's edge with bilberries and lingonberries; do the plants read well?
