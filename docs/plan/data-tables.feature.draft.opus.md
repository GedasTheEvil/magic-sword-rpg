# Monster, item, spell and class tables with a validator

Status: draft 2026-12-11, size M, needs nothing first.

## Idea

An RPG lives on its tables: monsters (stats, attacks, resistances, the three tiers of a family, model and texture,
facing), items (kind, slot, damage, armour, value, model), spells (school, rank, cost, effect), classes and skills.
dungeon-crawl kept them as C++ rows (`KINDS`, `ITEMS`); here they are many more and the user tunes them: a text
format in `content/tables/` (TSV or a simple key-value block format) loaded into typed rows, with a validator that
fails `make check` on a bad row (unknown model, missing texture, a stat out of range, a duplicate id).

## Plan

* Decide the format (TSV per table vs one block per row); a C++ loader in a GL-free library (`src/rules/`) that parses
  at the boundary into typed rows.
* Monster table first, with the reused models ([design.md](../design.md#monsters)): name of this world, tier, model,
  texture, facing, clip list, size in metres, stats.
* `bin/tablecheck` (or part of `make check`): every model and texture exists, every reference resolves.
* Unit tests of the loader and the checks.

## Play-test

* `bin/game`: the monsters in the bootstrap ring come from the table (names, sizes, textures).
