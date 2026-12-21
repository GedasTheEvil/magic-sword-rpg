# Broken items and the Repair skill

Status: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

The Repair skill (skills.tsv) does nothing: items never break. The user, 2026-12-20: MM's way. Some monsters' hits
break worn gear, a broken item does nothing until mended, the Repair skill mends it as Identify item identifies, and
smiths mend for a fee.

## Plan

* **Breaking**: a monsters.tsv column (`break`, a percent, empty 0): each hit that lands on a character has that
  chance to break one worn weapon or armour piece of theirs (picked at random among the unbroken ones; rings and
  amulets too, MM's way). Rats and the first beasts 0; give it to one later monster for the play-test. The message
  line: "Darius's Spear breaks!". Monster spells that break gear (acid, rust): a spell row's `break` chance, the same
  rule, comes with plan [monster-spells](monster-spells.feature.draft.opus.md).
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
  `tests/saves/` ([development.md](../development.md#save-games)).
* design.md: Items (broken), Party (Repair), Shops (repair; drop "Not yet: repair"). Unit tests: break roll (chance
  0 never, 100 always, only unbroken worn items), a broken item's numbers, repair power per rank and grandmaster,
  the shop fee with haggle, the save round trip and an old save loading unbroken.

## Play-test

* `bin/game --play tests/play/repair-skill.txt` (a monster with a break chance near the party, a character with
  Repair at expert, one broken sword in the grid, gold, next to the smith): fight until something breaks (the
  message line names it, the stats drop); right-click it to repair; repair the other at the smith for gold.
