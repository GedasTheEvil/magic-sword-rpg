# The release run of the solved scenarios takes 35 to 45 minutes: make it short

Status: draft 2026-12-30, size L, needs nothing first.

## Problem

The user, 2026-12-30: the run before a release tag (`tools/release_scenarios.sh`, plan
[solved-scenarios](solved/solved-scenarios.tooling.md)) takes too long. It grows with every solved plan: 232 scripts on 2026-12-26,
over 350 now. The user named the ways to look at: batching, optimizing, removing the less important ones.

No behaviour of the game may change. Goal (the agent's): under 10 minutes on the user's machine beside normal work.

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
  care: these two have `expect` lines, and step 5 would have found it only if they were due.

## Plan

In this order; measure the whole run after each step, stop when the goal is met, write the numbers here.

1. **A texture cache on disk** (helps every scenario, every push, and the player's own loading): the decoded, packed picture
   (BC5 for normal maps) in a folder outside git, keyed by path, size, time and a format version; written to a temporary name and
   renamed, for 9 games write at once. First try the cheap part: a faster PNG decoder. At most about 35 % of a load.
   Watch the size on disk and that a changed picture is never served old. If the player's game uses it too, that is a separate decision: ask.
2. **Batches**: one `bin/game` runs several scripts of the same start map, one after the other, keeping the textures and models
   loaded and making `GameState`, the party, the random seed, the clock, the fight and the screens anew. Dungeon-crawl's runner had batches; this one left them
   out on purpose ([scenario-runner](solved/scenario-runner.tooling.md)).
   * The danger is state that leaks from one script into the next. A script that fails in a batch runs again alone, and that
     result counts; say so in the output, for a leak must be repaired and not hidden.
   * Proof: every `result.txt` of a batched run equal line by line to the one run alone, in two different orders.
   * Small batches (5 to 10), the long scripts alone and first, so that no slot is left with a long one at the end.
   * A crash must name its script, and the rest of its batch runs again in a new game.
   * The time limit is per script, not per batch.
3. **Longest first**: the runner starts scripts in alphabetical order. Keep each one's seconds from the last run and start the long ones
   first. Small, independent of the others: may be done first.
4. **Fewer scripts** (list them for the user before deleting any; docs/plans.md already allows it when the checks are unit tests):
   * the 66 without `expect`: keep one a screen or place, drop the others, or give them an `expect`;
   * variants of the same rule (`-hated`, `-no-balt`, `-paid` ...) whose rule has a unit test;
   * shorten the ten longest: set them up with `at`, `quest`, `cleared` instead of walking there.
   Then a rule against new growth: `plan.py solve` already names the parked scripts with `expect` lines; let it also show the count and
   the last run's minutes.
5. **Only what the release touched**, if 1 to 4 are not enough: a script is due when its map, the tables or texts it names, or shared code
   (`src/`) changed since the last tag. Most releases touch `src/`, so this alone saves little; better: a fixed smoke set at every
   tag and a rotating part of the rest, every script seen once in N releases. This weakens the rule "every solved scenario passes before a
   tag" (AGENTS.md, Version): the user's decision.

Not worth it: skipping more drawing (the 3D view is already drawn only for shots and once a second, plan
[scenario-skip-view](solved/scenario-skip-view.tooling.md)); more games at once (memory and cores are the limit). Untested: what the interface, drawn
every frame, and the once-a-second view cost of the 15 s a 200 frames; perf a long script before step 2.

## How others do it

Web search 2026-12-30, summaries only, mostly vendors' blogs:

* Test selection by change (test impact analysis) is for quick feedback on a change; the full run stays for nightly and before a release, with an
  always-run set: [mabl](https://www.mabl.com/blog/test-impact-analysis), [playerzero](https://playerzero.ai/resources/test-impact-analysis-run-only-what-changed).
  So a nightly full run on `main` is an option too: the tag then needs only what changed since the last green night.
* One process for many tests is the fastest and its price is order-dependent failures; a middle way resets only the touched state:
  [the Maven isolation study](https://jonbell.net/publications/maven-surefire). Hence the proof in step 2.
* Fork servers (fuzzers) start each test from a loaded process. Not here without a trial: the game has threads and an open GL context, neither
  of which survives a `fork` safely.

## Questions for the user

* Step 4: may scripts be deleted from a list you approve, or only shortened?
* Step 5: must every solved scenario pass before each tag, or is a smoke set with a rotating part (or a nightly run) enough?

## Fixed when

The release run is under 10 minutes, or the user accepts the number reached; the results are the same as each script's alone; `docs/testing.md` (Release run),
`tools/release_scenarios.sh` and `tools/plan.py` name the new time.
