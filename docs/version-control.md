# Version control

Git in this repo. What an agent may do without asking (commits, worktrees) and what it must ask for:
[AGENTS.md](../AGENTS.md#git).

## Branches and commits

Trunk-based: `main` is the only long-lived branch and the only one that gets pushed. Run `make check` before each
commit. Opus and Fable models push `main` without asking, from the main folder only: after a commit there, or after a finished
worktree task. Before a push, `make tidy-push` tidies every caller of a changed header (cached, so a source already tidied
with the same input is skipped) and the kept scenarios run ([Before a push](#before-a-push)); fix what they find first.
Never from inside a worktree, never a task branch. Other models ask first.
`tools/commit.sh [--co-author WHO] [--push] [--tag NAME] [--no-check] MESSAGE [PATH...]` does it in one step: `make check`, the
commit (named paths, or every tracked change so a draft that arrived meanwhile stays out), the trailer line, and with
`--push` the checks [before a push](#before-a-push), then the push (refused off `main` or in a worktree; `--tag` for a release tag; `--no-check`
skips `make check`, only for a commit that touches no file it reads).
A commit that only touches plans (every named path, or with none every tracked change, a `docs/plan/` `.md` file: new,
edited, moved) needs no check (the user, 2026-12-20 and 2026-12-21): `commit.sh` skips `make check` itself and runs
only `plan.py lint` and `links` (half a second), and with `--push` runs nothing before the push while every commit not
yet pushed only touches plans. Named paths are committed alone (`git commit --only`): what another task staged stays out.

A release tag (`--tag`) of every tenth minor version (0.70.0, 0.80.0, ...) or a new PROUD needs the release run of the
solved scenarios first: `tools/release_scenarios.sh` ([testing.md](testing.md#release-run)); the others do not.

## Before a push

`tools/push_check.sh` (plan scenarios-before-push), run by both `commit.sh --push` and `lane.sh push`: `make tidy-push`
and, beside it, `make` and every kept scenario (`tests/scenarios/*.txt`; `make check` runs none). The scenarios run only
when a commit not yet on `origin/main` touches `src/`, `content/`, `media/` or `tests/scenarios/`; a pass is remembered
by the tree (`.git/push-scenarios.pass`), so a push that failed for another reason does not run them again, nor does one whose tree
differs only by plans. A plan committed on `main` during the check goes along; any other commit there: push again. A failure
stops the push and names the scenario. Keep a kept scenario well inside `SCENARIO_TIMEOUT` (start at the door, few
walking frames; the run names the five slowest): here it runs beside tidy, on a shared machine. One that times out runs
again alone before it fails the push ([testing.md](testing.md#scenario-tests)).

## Worktrees

Parallel tasks may run in a git worktree on a short-lived task branch (a "lane"), without asking. `tools/lane.sh`
does the steps, from the main folder:
1. `tools/lane.sh start NAME`: branch `NAME` and worktree `../msr-NAME` from the local `main` (never `origin/main`: that
   can be commits behind, and a plan it needs can look unimplemented there). Work and commit there.
2. `tools/job.sh start finish-NAME -- tools/lane.sh finish NAME [SCENARIO...]`, then `tools/job.sh wait finish-NAME 3600` with `run_in_background`:
   rebases on `main`, runs `make`, `make check` and the lane's scenarios in the worktree, fast-forwards `main`, builds in
   the main folder (the user play-tests there), removes the worktree and the branch. On a conflict it stops and lists the
   files: fix and `git add` them, then `finish` again. Any other stop leaves `main` as it was too; only a failed build in
   the main folder comes after the merge. A lane that changes only `docs/plan/` `.md` files runs just the plan checks
   (`plan.py lint` and `links`), no build and no `make check`, as `commit.sh` does. If it says the merge would touch uncommitted changes in the main folder: ask.
3. Opus and Fable models: `tools/lane.sh push [TAG]` (the checks [before a push](#before-a-push), then the push), once for several finished lanes.

Some conflicts do not happen (plan append-conflicts). A conflict in `.version` alone `finish` resolves itself
(`plan.py merge-version`: the higher number, the lane's bump counted again over a version `main` released meanwhile,
`-dev` while a plan waits); with another file in conflict it stops and lists that file. The tables (`content/tables/`),
[glossary.md](glossary.md) and [where-is-x.md](where-is-x.md) merge by union (`.gitattributes`): git keeps both sides'
lines, and a row changed by both is then there twice, which `bin/tablecheck` or `tools/docs_check.py` refuses: keep one.
Union can also bring back a row one side deleted right beside the other side's edit. A new table with rows of its own
must refuse a doubled row (`tests/unit/tables_test.cpp` checks every one).

`tools/lane.sh list` shows the lanes: commits ahead, clean or dirty, running jobs. One `finish` or `push` runs at a time;
the next ones wait in line by themselves: start them, no waiting loop of your own.
