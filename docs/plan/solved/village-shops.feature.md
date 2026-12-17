# Village trade: smith, herb woman, tavern

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs first: [village-npcs](village-npcs.feature.md).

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

## Done (2026-12-17)

Decisions (design.md [Trade](../../design.md#trade)): `shops.tsv` a row per shop (keeper, stock `ITEM N...`, kinds bought
and identified, identify fee, meal price); the keeper's Trade tile opens the shop's page (Buy: the shelf; Sell and
Identify: the selected one's pack; Back), Buy food a tile of its own. Prices: the value to buy, 30 % to sell (an
unidentified item half its base row's), Merchant haggles up to 30 %. Bought wares are identified. Left for later:
repair (items do not break yet), restock (time), the tavern's bed (plan [tavern-bed](../tavern-bed.feature.draft.opus.md)), the
tongue's price (plan languages).

## Play-test

`bin/game --play tests/play/village-shops.txt` (at the smithy's door, 300 gold).

* Space into the smithy, Trade: the shelf shows the wares with their counts; a click on the dagger buys it for Darius
  (gold 300 to 275, the message line says so), the dagger's count drops.
* Sell: Darius's pack, the potions and herbs dim; a click on an item sells it, the gold rises.
* Identify: the unknown sword (the "?") for 20 gold; press 2 or click Rūta's portrait: her pack shows.
* At the herb woman's: her shelf of potions and herbs, she buys Rūta's bilberries. At the tavern: Buy food (8 gold)
  adds 4 meals to the food count.
