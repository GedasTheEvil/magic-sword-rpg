# Lanes that add rows to the same table merge without a conflict

Status: draft 2026-12-27, size S, needs nothing first.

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
