# The run of the solved scenarios every tenth minor version only, unit tests before the others

Status: solved 2026-12-30. Was: draft 2026-12-30, size L, needs nothing first.

## Problem

The user, 2026-12-30: the run before a release tag (`tools/release_scenarios.sh`, plan
[solved-scenarios](solved-scenarios.tooling.md)) takes too long. It grows with every solved plan: 232 scripts on 2026-12-26,
over 350 now. The user named the ways to look at: batching, optimizing, removing the less important ones.

No behaviour of the game may change.

## Decided (the user, 2026-12-30)

* The run is mandatory every tenth minor version only: 0.70.0, 0.80.0, ..., and at each new PROUD (1.0.0). Any other tag, 0.63.0 or 0.71.1, needs
  the unit tests alone.
* A tenth version may be jumped over (0.69.0, then 0.71.0 because 0.70.0 never lost its `-dev`): then the next tag runs them (the agent's
  reading: a run is due when no tag since the last multiple of ten had one).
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
  [guards-fight-alone](../guards-fight-alone.bug.md), by five scripts of solved plans. So cut with
  care: the unit test comes before the deletion.

## Plan

1. **The gate by version**: a function in `tools/plan.py` says whether a version's tag is due for the run, from the version and the last tag: due
   when PROUD, or DEFAULT divided by ten, is higher than in the last tag (0.69.0 to 0.71.0 is due, 0.70.0 to 0.70.1 is not). `solve` prints
   the run beside the tag command only then, else one line with the next version that needs it. Test it in `tools/plan_test.py`.
   AGENTS.md (Version), docs/plans.md (Solved) and docs/testing.md (Release run) say the same.
   `tools/release_scenarios.sh` stays as it is, also to run by hand.
2. **Unit tests for what only a scenario checks.** Go through the solved scripts with `expect` lines; most rules have a unit test already. For the gaps: write it. Where the
   rule sits in `src/game/` (no unit test reaches it), move the decision to `src/rules/` first. guards-fight-alone was exactly that: a rule
   in `src/game/exploration.cpp`, seen by two scenarios and by no unit test.
3. **The list for the user**: each solved script with one word: covered (by which unit test), picture only, or kept and why. Delete after the
   user's yes. Picture-only ones: 66 without an `expect`.
4. docs/plans.md, Solved: a plan's scenarios are deleted when it is solved, once their checks are unit tests; none is parked but one
   whose picture is worth a later look.

Not part of this: the push still runs the kept scenarios. If those, or the run every tenth version, get too slow, the ways found here, best first: a disk cache of decoded
textures (about 35 % of a load at most; it may help the player's loading too), the longest script first, batches of one map in one game (danger: state
leaking from script to script; the proof is `result.txt` equal to the run alone).

## State (2026-12-30)

* Steps 1, 2 and 4 are done. The audit: 285 scripts with `expect`, 196 covered by unit tests already, 45 with a gap, 25 only the running
  game can check, 19 a thin path (a screen opened, a talk). The other 66 have no `expect`.
* Closed by unit tests: 27 of the gaps. For that five decisions moved out of `src/game/`: `walkerAttacked` (reputation.h),
  `TrapState::chestUse`, `openCoachOn` (links.h), `dealTerms` (talk_options.h), `quickAsks` (magic.h). The other gaps keep their script.
* Step 3: 308 scripts deleted (the user, 2026-12-30), 43 kept.

## Risk

A fault in `src/game/` that no unit test reaches is found up to ten versions later, or in play, and more scripts will be out of date
at once. Step 2 is the answer to it, so it comes before step 3's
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

`plan.py solve` and the documents ask for the run at every tenth minor version only; every rule checked by a deleted script has a unit test; the approved scripts are gone.
