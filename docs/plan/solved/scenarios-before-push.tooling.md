# The kept scenarios run before a push

Status: solved 2026-12-22. Was: draft 2026-12-22, size S, needs nothing first.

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

## As built

* One shared piece, `tools/push_check.sh`, run by `commit.sh --push` and `lane.sh push` (they differ only in what
  surrounds it): docs in [version-control.md](../../version-control.md#before-a-push). The old `COMMIT_PUSH_CHECK` and
  `LANE_PUSH_CHECK` test overrides are gone (`PUSH_BUILD`, `PUSH_TIDY`, `PUSH_SCENARIOS`).
* The agent's choices: it runs `make` before the scenarios (a `--no-check` or plans-only commit can leave the binary
  stale); the scenarios keep the 120 s limit (a slow one is shortened, not the limit raised); a pass is remembered by the commit's tree, not by its hash, and only
  when the game's folders held nothing uncommitted; a push stops if HEAD moved while it ran; `lane.sh push` now skips
  tidy-push for a plans-only push, as `commit.sh` did.
* `magic-normal-spells`: not split; `wait 2s` became `wait 40` (frames), every `expect` kept, the bolt's hit still in
  `shot burnt`. It took 101 s alone before, 21 to 48 s after.
* `house-text-overflow` went over 120 s beside tidy (68 s alone): it starts at the door now (`walk forward 0.2`, not 5),
  8 s, every `expect` kept.
* Tests: `tools/commit_test.sh` (a failing scenario refuses the push and is named, a plans-only push runs none, a push
  without game files runs none, one tree not twice).
