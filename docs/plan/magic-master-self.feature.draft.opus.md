# Magic: the master-rank spells of spirit, mind and body

Status: draft 2026-12-24, size M, prio low, needs [magic-expert-effects](magic-expert-effects.feature.draft.opus.md), [monster-conditions](monster-conditions.feature.draft.opus.md) first.

## Idea

The self schools' half of the master rank; everything said in [magic-master](magic-master.feature.draft.opus.md) about
the path, scrolls and teachers holds here. May be implemented without the user (2026-12-23: "drafts AND the
implementation"); names and numbers open to change.

## Plan

Cells: master, grandmaster.

| id | Name | School | Mana | Recovery | Target | Effect | Amount | Size | Length |
|---|---|---|---|---|---|---|---|---|---|
| call_back | Call Back | spirit | 20 | 4 | character | raise | - | 1440 - (minutes a level) | - |
| shared_bread | Shared Bread | spirit | 25 | 3 | party | share | 0:3 0:4 | - | - |
| soul_lash | Soul Lash | spirit | 15 | 3 1.5 | monster | strike | 10:2d4 | 4 (m) | - |
| clear_mind | Clear Mind | mind | 15 | 2 | character | cure insane | - | 60 - | - |
| great_dread | Great Dread | mind | 15 | 3 | none | frighten_all | - | 30 (m) | 5:3 5:5 |
| mind_storm | Mind Storm | mind | 25 | 3 2 | monster | bolt | 12:1d12 | - | - |
| cure_disease | Cure Disease | body | 10 | 2 | character | cure diseased | - | 60 - | - |
| heavy_hand | Heavy Hand | body | 20 | 3 2 | monster | bolt | 30:1d5 | - | - |
| ward_of_flesh | Ward of the Flesh | body | 20 | 3 | party | ward | 0:1 | - | 0:60 |

* **raise**: a dead one, dead no longer than the size: 1 health, weak, no longer dead. The temple stays for the stoned.
* **share**: the health of all not dead or stoned in one pot, + the amount, dealt out evenly, none past its maximum.
* **strike** with a size: only within that many metres; else "too far", no mana spent. One code with magic-master's: the plan
  built first makes it.
* **ward**: refuses weak, poisoned, diseased, paralysed and stoned from monsters and traps; each refusal takes one of its
  amount (the level); at 0 it ends.
* **frighten_all**: Frightened on each in sight; the undead resist mind.
* Clear Mind: nobody drives a character insane yet; keep the row, sell its scroll only once something does.
* **Items**: scrolls (Latin) alone, no rune sticks: from expert on these schools are the books' (the user, design.md open
  question 1). Level 7, rank master, price 13 x mana. Sold 1 each: Call Back, Cure Disease, Shared Bread at Ambrosius
  (R); Great Dread at Skaistė (K); the rest found.
* design.md Magic: the master table.

## Unit tests

`tests/unit/magic_test.cpp`: each number and refusal; raise's age limit; the pot's remainder; the ward's count; an insane,
a stoned one; the undead not frightened.

## Play-test

* `tests/play/magic-master-self.txt`: the nine scrolls, Darius dead, Rūta diseased, wolves near.
* Call Back on Darius, Shared Bread, Cure Disease; Great Dread sends the pack running.
