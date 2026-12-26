# tables.h split by table, so a new column rebuilds its users only

Status: solved 2026-12-26. Was: draft 2026-12-24, size M, needs nothing first.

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

## As built (2026-12-26)

Forward declarations were enough, no umbrella header: `Tables`' special members are in `tables.cpp`. Compiled files (of 281,
game, tools and tests) that a change of the header rebuilds, from the build's `.d` files; before, each was one of `tables.h`'s 198:

| Header | Rebuilds |
|---|---|
| `monster_row.h` (monsters, clips) | 61 |
| `decor_row.h` (decor, flames, textures) | 42 |
| `item_row.h` (items, enchantments, mixes, rune signs) | 81 |
| `people_row.h` (people, buildings, coaches) | 56 |
| `spell_row.h` | 37 |
| `calendar_row.h` (months, weekdays, factions), `trap_row.h` | 4 each |
| `rule_names.h` (skills, ranks, slots, damage types, conditions, item kinds, effects) | 160 |
| `tables.h` (`Tables`, loaders) | 198 |
| `model_info.h` | 68 (204 before) |

* Unlike the plan: the names `ItemKind`, `Effect` and `SpellEffect` are in `rule_names.h`, so `character.h`, `party_tables.h`
  and `character_stats.h` need no row header; a new spell effect or skill still rebuilds 160. Factions lie with the calendar, traps
  have a header of their own, `BoxColumn` is in `collision_box.h`.
* A header names a row by the forward declaration in `tables.h`; the `.cpp` that reads it includes the row's header.

## Risk

Medium: conflicts with open lanes (hence the timing), none for the game's behaviour. Stop if forward-declared rows
save less than a third of the compiles for a monster column.
