# The kept scenarios run before a push

Status: draft 2026-12-22, size S, needs nothing first.

## Problem

From the friction analysis of 2026-12-12 to 2026-12-22 (the user, 2026-12-22): `magic-normal-spells`, a kept
scenario, failed on `main` from about 2026-12-21 (plan passive-skills raised Bruno's mana) until 2026-12-22, unseen:
`make check` runs no scenario, and nothing else runs them all. The lane that met it had to prove that the failure was not
its own. Seen once in these 10 days, but silent.

## Plan

* `tools/commit.sh --push` runs the kept scenarios (`tests/scenarios/*.txt`, 12 now) when a commit not yet pushed
  touches `src/`, `content/`, `media/` or the scenarios; plans-only pushes skip them as they skip tidy. It runs them
  beside `make tidy-push`. A failure stops the push.
* A pass is remembered by commit, so the same tree does not run twice.
* `magic-normal-spells` takes 106 to 143 s, near the 120 s limit of `SCENARIO_TIMEOUT`: split it, or shorten its
  waits, without losing an `expect`.

## Check

* `tools/commit_test.sh`: a failing scenario refuses the push, a plans-only push runs none.
