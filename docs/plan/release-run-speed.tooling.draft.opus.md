# Unit tests alone before a release: the run of the solved scenarios goes

Status: draft 2026-12-30, size L, needs nothing first.

## Problem

The user, 2026-12-30: the run before a release tag (`tools/release_scenarios.sh`, plan
[solved-scenarios](solved/solved-scenarios.tooling.md)) takes too long. It grows with every solved plan: 232 scripts on 2026-12-26,
over 350 now. The user named the ways to look at: batching, optimizing, removing the less important ones.

No behaviour of the game may change.

## Decided (the user, 2026-12-30)

* Unit tests alone are enough before a tag: no solved scenario has to pass.
* Solved scenarios may be deleted, from a list the user approves.

## Measured (2026-12-30, 16 cores, another release run beside it: the seconds are rough, the shares good enough)

* The last whole run: 340 scripts in 2107 s, 9 at once, about 56 s of a slot each. The gate held back 836 s (summed) for memory and
  load: a game takes 1.1 to 2.1 GB.
* **Loading is the larger part of a typical script.** CPU seconds (user + system) of a script that only loads the map and waits 1 frame:
  test-region 14, pagirys 22, ritterburg 23, kernave 26. Another 200 frames: about 15 to 17 more. The average script has 225 frames (351 result files).
* The load of kernave (perf): decoding PNG (`stbi`) 30 %, packing normal maps (`Bc5::encode`) 9 %, llvmpipe and its compiled
  shaders 34 %, kernel (mostly memory) 15 %. 340 runs decode the same pictures 340 times.
* By `game.log`, a load is "place decor" 3.4 s, "Fight::enter" 2.0 s, "build the view" 0.6 s of 6.7 s on average.
* Few long ones: 10 scripts have 32 % of all frames, 58 have 73 %. bandit-lair-cell alone 5241, vilkakalnis-mine-gate 3566.
* Maps: pagirys starts 111 scripts, kernave 54, test-region 52, medvegalis 31: four maps, 7 of 10 scripts.
* 66 scripts have no `expect`: they prove only that nothing crashes and every command (`go`, `tile`) works; nobody looks at their
  shots at a release.
* What the runs found: 35 of 232, then 15 of 285 failed, all scripts out of date; then 1 of 340 (region-monster-reset, not looked into). The run
  for 0.63.0 found **a real fault** the unit tests, `make check` and a play-test had missed: plan
  [guards-fight-alone](guards-fight-alone.bug.draft.opus.md), by leitis-guards-fight and medvegalis-fort-life, both of solved plans. So cut with
  care: the unit test comes before the deletion.

## Plan

1. **The gate goes**: a tag needs `make check` and the push's own checks (tidy-push, the kept scenarios of plans not solved yet), nothing more. Change
   AGENTS.md (Version), docs/plans.md (Solved), docs/testing.md (Release run), and what `tools/plan.py solve` prints beside the tag command.
   `tools/release_scenarios.sh` stays as a tool to run by hand, or goes with step 3 if hardly any scripts are left.
2. **Unit tests for what only a scenario checks.** Go through the solved scripts with `expect` lines; most rules have a unit test already. For the gaps: write it. Where the
   rule sits in `src/game/` (no unit test reaches it), move the decision to `src/rules/` first. guards-fight-alone was exactly that: a rule
   in `src/game/exploration.cpp`, seen by two scenarios and by no unit test.
3. **The list for the user**: each solved script with one word: covered (by which unit test), picture only, or kept and why. Delete after the
   user's yes. Picture-only ones: 66 without an `expect`.
4. docs/plans.md, Solved: a plan's scenarios are deleted when it is solved, once their checks are unit tests; none is parked but one
   whose picture is worth a later look.

Not part of this: the push still runs the kept scenarios. If those get too slow, the ways found here, best first: a disk cache of decoded
textures (about 35 % of a load at most; it may help the player's loading too), the longest script first, batches of one map in one game (danger: state
leaking from script to script; the proof is `result.txt` equal to the run alone).

## Risk

A fault in `src/game/` that no unit test reaches is found later, in play. Step 2 is the answer to it, so it comes before step 3's
deletions.

## How others do it

Web search 2026-12-30, summaries only, mostly vendors' blogs:

* Test selection by change (test impact analysis) is for quick feedback on a change; the full run stays for nightly and before a release, with an
  always-run set: [mabl](https://www.mabl.com/blog/test-impact-analysis), [playerzero](https://playerzero.ai/resources/test-impact-analysis-run-only-what-changed).
  So a nightly full run on `main` is an option too: the tag then needs only what changed since the last green night.
* One process for many tests is the fastest and its price is order-dependent failures; a middle way resets only the touched state:
  [the Maven isolation study](https://jonbell.net/publications/maven-surefire).
* Fork servers (fuzzers) start each test from a loaded process. Not here without a trial: the game has threads and an open GL context, neither
  of which survives a `fork` safely.

## Fixed when

No document or tool asks for the release run before a tag; every rule checked by a deleted script has a unit test; the approved scripts are gone.
