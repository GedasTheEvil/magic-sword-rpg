# Lanes that add rows to the same table merge without a conflict

Status: solved 2026-12-27. Was: draft 2026-12-27, size S, needs nothing first.

From the friction check of 2026-12-27 (transcripts and job logs since 2026-12-22).

## Problem

32 of 115 `tools/lane.sh finish` jobs failed, 16 of them on a rebase conflict; each is read, solved by hand and checked again (a finish takes 3.6
minutes at the median, 12 at the 90th percentile). The transcripts name 68 conflicted files. About half are lists where two lanes each added a row at the same
place, and the answer is always "keep both": `buildings.tsv` 10, `npcs.tsv` 7, `shops.tsv` 3, `decor.tsv`, glossary.md 5, where-is-x.md 5,
the tests' list in `tools/check_stages.sh`; `.version` 2.

## Plan

* `.gitattributes` with `merge=union` for `content/tables/**/*.tsv`, `docs/glossary.md` and `docs/where-is-x.md`: git keeps both sides' lines. Two edits of the
  same row then leave it twice: `bin/tablecheck` refuses an id twice in every table (add the check where one lacks it), `tools/docs_check.py` a
  glossary term twice.
* `tools/check_stages.sh`: one test a line, in alphabetical order, so that neighbours seldom meet.
* `.version`: `lane.sh finish` solves a conflict in it by itself: the higher number, `-dev` as `plan.py lint` wants it.
* Not `design.md`, not the maps: there a person must read both sides.

## Check

* `tools/lane_test.sh`: two lanes that each add a row to one table, both finish; two that change the same row: the check fails and names it.

## As built

* `.gitattributes`: `merge=union` for `content/tables/**/*.tsv` (every table), `docs/glossary.md`, `docs/where-is-x.md`.
  No table is left out. A row changed twice is refused by all of them; only `names.tsv` lacked the check (now: the same
  name, sex and homeland again). `tests/unit/tables_test.cpp` doubles the last row of every table and wants an error.
* Tables with several rows of one key or an order that matters: `names.tsv` (a name in another homeland or sex is
  another row, so two lanes that change the homeland of one name leave both, unrefused), `months.tsv`, `weekdays.tsv`,
  `attribute_bonus.tsv` (order checked, a doubled row breaks it), `party_default.tsv` (exactly four rows),
  `rune_signs.tsv`, `spells.tsv` (file order shows; union puts `main`'s rows first, as a hand merge would).
* Also: `splitTsv` refuses the header row again (two merged header edits would leave the old one as a data row).
* `docs_check.py` refuses a glossary term and a where-is-x feature twice. The glossary had six terms twice: merged into
  one row each. Two changes of a feature's own first cell are two features to it: unrefused.
* `.version`: `plan.py merge-version` does the sum, `lane.sh` calls it. "The higher number" is not enough when `main`
  released the number meanwhile: the lane's bump is then counted again on top. With another file in conflict too,
  `finish` lists only that one and settles `.version` on the next run.
* `check_stages.sh`: one test a line by the tool's path, the same 32 commands as before. The slow ones are no longer
  first; the `mapcheck` parts, built by a loop, still start before the list.
* The cost of that order: the plan stage's checks took 40 s in the old order and 51 s in the new one (one run each, on a
  loaded machine whose load rose between them).
