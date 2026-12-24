# Shops never restock: the errand's gifts can sell out

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

## Repro

1. Take the duke's errand (plan [errand-gifts](../errand-gifts.feature.md)).
2. Buy all four pieces of amber at Rimtautas' in Medvėgalis, sell them again (or lose them). The same with Radko's two sables.

## Expected

The gift can always be had again: the main story goes on.

## Actual

`Party::bought` counts for ever, what the party sells is not put on the shelf: no amber, no answer from Konrad, no end to the errand.

## Fix

Shops restock, as in Might and Magic 6/7, all of them (docs/design.md, Trade, Restocking; the agent's choice, open to change):

* On each First Day (`restockWeek`) a shop has its whole stock again and other enchanted pieces. A week of the calendar, no
  timer of its own per shop: easy to tell the player.
* `restock` runs when Trade is taken: it drops what the party bought (`Party::bought`) of an earlier week's lot.
* Saved: the tag `stock-week` SHOP WEEK. An old save lacks it: the first week's lot, so past the first week every shop is
  full at the next visit.

## Fixed when

* `tests/unit/dukes_errand_test.cpp`, `magic_shop_test.cpp`: sold out one week, whole the next, an old save's too.
* `tests/scenarios/solved/quest-goods-sold-out.txt`: all the amber bought; after midnight it is back. (Tried in the game with a
  save and a load between too: still gone until then. Left out of the script, the second map load doubles its time.)

## Play-test

* `bin/game --play tests/play/quest-goods-sold-out.txt`: before Rimtautas' door on a Seventh Day, 23:50. Buy all four pieces of
  amber: the shelf has none left.
* Ten seconds after midnight (or after a rest) take Trade again: four pieces of amber.
