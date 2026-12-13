# Foraging: mushrooms, berries and herbs picked in the region

Status: draft 2026-12-13, size M, needs first: [village-map](village-map.feature.draft.opus.md).

## Idea

The village's people forage, and so does the party: reagents ([game-lore.md](../game-lore.md#reagents-proposal),
[design.md](../design.md#alchemy)) grow in the region and are picked into the inventory. The first quests ask for
them (plan village-quests); alchemy uses them later.

## Plan

* Reagent items (items tables): chanterelle, bilberry, lingonberry, St John's wort, wormwood, linden blossom, fly
  agaric; 1 x 1 cells, inventory pictures, a value; no effect yet (alchemy is its own plan).
* Pickable things in a region: a map line (e.g. `forage chanterelle X Z [count N radius R]`), drawn as small decor
  models (a mushroom cluster, a berry bush, a herb clump), picked with the use key or a click within reach: the item
  goes to the active character's grid (or the next with room), the message line says it, the plant is gone.
* Regrowth: picked spots stay picked for now (time and regrowth wait for open question 2, time).
* Placed in the village region (Pagirys): chanterelles and fly agaric in the forest, bilberries and lingonberries at
  the bog's
  edge, St John's wort and wormwood by the fields, linden blossom on the village's lindens.
* Unit tests: the map line's parse and errors, picking (to whom, a full party).

## Play-test

* `bin/game --map content/maps/pagirys --at X Z` (the forest near the village): pick a few mushrooms and berries;
  they show in the grid with their names on right-click.
