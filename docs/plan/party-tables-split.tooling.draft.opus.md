# party_tables.h split by table, and character.h without it

Status: draft 2026-12-27, size M, needs nothing first.

From the architecture review of 2026-12-27. [tables-header-split](solved/tables-header-split.tooling.md) left this for later, "once this one has shown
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
