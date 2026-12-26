# Magic: the master-rank spells of spirit, mind and body

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size M, prio low, needs [magic-expert-effects](magic-expert-effects.feature.md), [monster-conditions](monster-conditions.feature.md) first.

## Idea

The self schools' half of the master rank; everything said in [magic-master](magic-master.feature.md) about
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

## As built (the implementer's choices, open to change)

* The effect of Great Dread is `afflict_all` with the `condition` cell frightened, not frighten_all; only enemies, not a
  beast or guard that means no harm; ahead, as Sea of Flames. Each further one on a monster lasts half as long.
* Call Back: refused, nothing used up, on one not dead, of stone or dead too long. The dead now keep the minute they died;
  one dead in an older save counts from the time that save noted (often the game's first day): then the temple.
* Call Back as the quick spell (Z) asks whom, as nobody can cast it on themselves.
* The whole party down wakes at the map's start as before, its dead too: there the spell changes nothing.
* Shared Bread: whoever is unconscious counts with their health below 0, and wakes. Refused with less than 1 each.
* The ward counts for each character alone; it does not stop the weakness after haste.
* Prices 13 x mana. Clear Mind is neither sold nor found (`treasure` 0). The signs are the implementer's.

| Cast | Damage | Every | A second | Gold a cast |
|---|---|---|---|---|
| Thunderbolt, expert 10 (for comparison) | 45 | 2.5 s | 18 | - |
| Mind Storm, scroll at 7 | 57 | 3 s | 19 | 325, found only |
| Heavy Hand, scroll at 7 | 51 | 3 s | 17 | 260, found only |
| Soul Lash, scroll at 7 | 45, within 4 m | 3 s | 15 | 195, found only |

Bought: Call Back 260 (a temple heals the whole party for 40 to 50, but in town), Cure Disease 130, Shared Bread 325 (21 health more), Great Dread
195 (26 seconds; no damage, the next one 13). None of the bought ones hurts a monster.

## Play-test

* `tests/play/magic-master-self.txt`: the nine scrolls (gilt), Darius dead, Rūta diseased, wolves near.
* Call Back on Darius, Shared Bread, Cure Disease; Great Dread sends the pack running.
