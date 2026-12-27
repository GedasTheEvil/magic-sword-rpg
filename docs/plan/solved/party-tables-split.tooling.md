# party_tables.h split by table, and character.h without it

Status: solved 2026-12-27. Was: draft 2026-12-27, size M, needs nothing first.

From the architecture review of 2026-12-27. [tables-header-split](tables-header-split.tooling.md) left this for later, "once this one has shown
its worth".

## Problem

`src/rules/party_tables.h` holds the rows of the classes, skills, quests, shops, awards and more. 114 of the 291 compiled files rebuild when it changes,
113 for `character.h`, which includes it although it only takes `PartyTables` and `ClassRow` by reference. It or its .cpp changed in 10 of the last
58 plans that touched `src/`. The push check tidies every including file: 89 and 91 sources on days such a header changed.

## Plan

* First, an hour: `character.h` forward-declares `PartyTables` and `ClassRow` and drops the include; the files that use the tables include them.
  `src/world/region.h` does the same with `tables.h` (76 files rebuild for it).
* Then the cut of `tables.h`: `quest_row.h`, `shop_row.h`, `class_row.h`, `award_row.h` beside it; `party_tables.h` keeps `struct PartyTables`, the
  parsers and the loader.
* Leave `src/world/tables.cpp` whole (1,517 lines, one parser a table, easy to find).

## Must not change

Names, table formats, error texts, saves. Moves and includes only.

## Check

* `make check`. Count the files that rebuild for each header before and after (`grep -l HEADER -r build --include=*.d`); write the numbers here.

## As built (2026-12-27)

Compiled files (of 301 to 303: game, tools and tests) a change of the header rebuilds, from the build's `.d` files by file name. The numbers in
Problem were too low: that count missed paths such as `src/rules/../world/tables.h`.

| Header | Before | After |
|---|---|---|
| a class, skill, condition, portrait or name column (`class_row.h`) | 138 | 36 |
| an award or knowledge column (`award_row.h`) | 138 | 40 |
| a quest column (`quest_row.h`) | 138 | 15 |
| a shop or hireling column (`shop_row.h`) | 138 | 26 |
| `party_tables.h` (`PartyTables`, parsers, loader) | 138 | 91 |
| `tables.h` (`Tables`, loaders) | 213 | 150 |
| `character.h` | 137 | 137 |
| `region.h` | 132 | 132 |

* Beyond the plan: every header in `src/` that takes the tables only by reference dropped their include, not just `character.h` and
  `region.h`: `src/rules/party_names.h` (the shared enums, `SkillLevel`, forward declarations; 138) and `src/world/tables_fwd.h` (forward
  declarations; 213). Those two change only with a new enum or a new row type.
* `PartyTables`' special members, `skill` and `condition` are in `party_tables.cpp`, as `Tables`' are.
* `character.h` itself still rebuilds 137: its own changes were not the subject.
