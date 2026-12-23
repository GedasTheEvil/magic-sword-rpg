# tables.h split by table, so a new column rebuilds its users only

Status: draft 2026-12-24, size M, needs nothing first.

No behaviour of the game changes and tests cover it: may be implemented without the user. Do it while no other lane is
open, or as the first merge after a batch: it moves lines that many plans touch.

## Problem

`src/world/tables.h` (779 lines) holds the rows of thirteen tables and the enums of all of them. 179 of the 264
compiled files include it (48 headers do directly), and 52 commits of the last three weeks changed it, more than any
other header. So nearly every feature recompiles two thirds of the game and its tests: of the 182 commits of the last
two weeks that touch `src/`, 68 recompile over half of the files (median 124).

Typical changes need far less: banya added a value to `FlameKind`, pirtis one and a price, wolves a `pack` flag for
monsters, coach-schedules the weekdays of a coach. Counted from the include lists and the names each file uses, of
those 179:

| Rows | Files that need them |
|---|---|
| decor, flames, textures | 52 |
| months, weekdays, factions, mixes, rune signs | 55 |
| monsters, clips | 72 |
| people, buildings, coaches | 97 |
| spells | 127 (most only for `SpellEffect` in `Buff`, `src/rules/character.h`) |
| items, enchantments, skills | 137 |

## Plan

* Move, not rewrite: new headers beside it: `monster_row.h`, `decor_row.h`, `item_row.h` (with `Slot`, `Skill`,
  `Rank`, `DamageType`, `Condition` in `rule_names.h`), `spell_row.h`, `people_row.h`, `calendar_row.h`. Each holds
  the row, its enums and its name arrays, comments included.
* `tables.h` keeps `struct Tables`, the parsers and the loaders. It forward-declares the rows. `Tables` holds vectors
  of rows, which need the full type only where a `Tables` is made, copied or destroyed or a row is read: so its
  constructor, destructor and moves go into `tables.cpp`. Try this first in one hour; if designated initializers of
  `Tables` in the tests stand in the way, the tests include an umbrella `all_rows.h`.
* A file includes the row headers it uses. `character.h` takes `item_row.h` and the effect names, not the monsters,
  decor and people.
* `tables.h` includes `../model/model_info.h` only for `ClipFiles`: that goes with `monster_row.h`, and
  `skinned_mesh.h` with it (185 files today).
* Leave `tables.cpp` whole (1,360 lines, one parser per table, easy to find) and `party_tables.h` for later: the same
  cut there (`QuestRow` and `ShopRow` out, where a third of its changes land) once this one has shown its worth.

## Must not change

Names, namespaces, table formats, error texts, saved data. Pure moves: no function body changes besides `Tables`'
special members.

## Check

* `make check`, `make tidy-all`, the kept scenarios.
* `touch` each new header and count the compiles (`make -n | grep -c -- ' -c '`), the table above again with real
  numbers here.

## Saves

A new monster column recompiles about 72 files instead of 179, a new flame or decor column 52. Eight of the last
fourteen changes to `tables.h` were of that kind. For monster-spells, monster-conditions, monster-time-of-day
(monsters), night-lights and windmill-sails (decor), more towns (people). Spell and item plans gain little.

## Risk

Medium: conflicts with open lanes (hence the timing), none for the game's behaviour. Stop if forward-declared rows
save less than a third of the compiles for a monster column.
