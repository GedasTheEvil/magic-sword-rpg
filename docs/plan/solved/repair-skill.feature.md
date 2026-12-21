# Broken items and the Repair skill

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

The Repair skill (skills.tsv) does nothing: items never break. The user, 2026-12-20: MM's way. Some monsters' hits
break worn gear, a broken item does nothing until mended, the Repair skill mends it as Identify item identifies, and
smiths mend for a fee.

## Plan

* **Breaking**: a monsters.tsv column (`break`, a percent, empty 0): each hit that lands on a character has that
  chance to break one worn weapon or armour piece of theirs (picked at random among the unbroken ones; rings and
  amulets too, MM's way). Rats and the first beasts 0; give it to one later monster for the play-test. The message
  line: "Darius's Spear breaks!". Monster spells that break gear (acid, rust): a spell row's `break` chance, the same
  rule, comes with plan [monster-spells](../monster-spells.feature.draft.opus.md).
* **Broken** (`Item`: a `broken` flag, src/rules/item.h): stays worn, drawn red in the grid and on the doll, gives no
  armour, damage or enchantment (a broken weapon fights as a fist); the item info box says "Broken". Sells as MM's
  broken items do (a fraction of the price; the implementer's number, in shops.tsv or a constant).
* **Repair skill**, as Identify item: an item needs a repair power (an items row's `repair` column, else derived from
  its value or treasure level: the implementer's choice, in design.md); a character's power is the skill's level
  times its rank's factor (as `identifyPower`), grandmaster mends anything. A right-click on a broken item: the
  party's best repairer tries (any conscious member); a refusal says what it needs ("The Spear needs Repair 3: best is
  Egle with 2").
* **Shops**: the smith mends weapons and armour, the herb woman / general shop the rest (rings, amulets, other
  gear), for a share of the item's value (about 1/5, a shops.tsv number); the Merchant haggle cuts the fee as it does
  prices. A shop tile "Repair" on the building screen, as Identify's (if shops identify by then) or its own.
* **Save**: `broken` is new saved data: a new tag, default unbroken for old saves; the format version's fixture in
  `tests/saves/` ([development.md](../../development.md#save-games)).
* design.md: Items (broken), Party (Repair), Shops (repair; drop "Not yet: repair"). Unit tests: break roll (chance
  0 never, 100 always, only unbroken worn items), a broken item's numbers, repair power per rank and grandmaster,
  the shop fee with haggle, the save round trip and an old save loading unbroken.

## As built (2026-12-21)

* Difficulty: the item's value (itemValue) over 30 gold, rounded up, at least 1 (no items column). Power: as
  identifyPower. A broken item sells for a quarter (`BROKEN_SALE_DIVISOR`).
* shops.tsv `repair` (percent of the value, 20 at the smith and the herb woman) and `mends` (kinds; empty: the kinds
  it buys; the herb woman `jewellery`). The shop page's Repair tile mends from the pack: a worn item is taken off
  first.
* Saved as a new last field of the `worn` and `item` lines (no new version; v1.sav loads every item whole).
* The ooze breaks (10 %); `give N ITEM!` and party_default.tsv's `ITEM!` give a broken one; scenario field `broken N`.
* Monster spells that break gear: with plan monster-spells, as the draft says.

## Play-test

* `bin/game --play tests/play/repair-skill.txt` (before the smithy; character 1 Repair expert 2, a broken sword and a
  broken plate armour in the grid, red): I, right-click the sword: mended; the plate: "needs Repair 10".
* Then F, Trade, Repair: a click on the plate mends it for 60 gold.
* `bin/game --play tests/play/repair-skill.ooze.txt` (the ooze ahead, character 1 in sword, armour, helm, boots): let
  it bite; now and then "...'s Leather armour breaks!", the item turns red, the Stats page's armour drops.
