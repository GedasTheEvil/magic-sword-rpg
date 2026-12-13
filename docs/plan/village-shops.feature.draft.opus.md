# Village trade: smith, herb woman, tavern

Status: draft 2026-12-13, size L, needs first: [village-npcs](village-npcs.feature.draft.opus.md).

## Idea

MM's shops on the building screen: buy, sell, repair, identify. The village's smith sells weapons and armour, the
herb woman reagents and simple potions (once alchemy has them), the tavern food and a bed (once time exists, open
question 2).

## Plan

* The building screen's shop page (MM's: the wares on shelves or a table, the party's grid beside): buy with the
  party's gold, sell from a character's grid at a share of the value, prices by the item's value.
* Stock per shop in a table (`content/tables/shops.tsv`): shop id, item ids, counts; restock: later (time).
* Smith: the basic weapons and armour of the items table, repair of broken items if items break by then.
  Herb woman: the reagents (plan foraging), identify for a fee. Tavern: talk only until time exists.
* Unit tests: buying (gold, room, refused), selling (price share, the purse).

## Play-test

* `bin/game` in the village: at the smith, buy a dagger and sell an item; the gold changes, the grid too.
