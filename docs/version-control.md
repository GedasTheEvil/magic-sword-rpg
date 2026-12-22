# Version control

Git in this repo. What an agent may do without asking (commits, worktrees) and what it must ask for:
[AGENTS.md](../AGENTS.md#git).

## Branches and commits

Trunk-based: `main` is the only long-lived branch and the only one that gets pushed. Run `make check` before each
commit. Opus and Fable models push `main` without asking, from the main folder only: after a commit there, or after a finished
worktree task. Before a push, `make tidy-push` tidies every caller of a changed header (cached, so a source already tidied
with the same input is skipped); fix what it finds first. Never from inside a worktree, never a task branch. Other models ask first.
`tools/commit.sh [--co-author WHO] [--push] [--tag NAME] [--no-check] MESSAGE [PATH...]` does it in one step: `make check`, the
commit (named paths, or every tracked change so a draft that arrived meanwhile stays out), the trailer line, and with
`--push` `make tidy-push` then the push (refused off `main` or in a worktree; `--tag` for a release tag; `--no-check`
skips `make check`, only for a commit that touches no file it reads).
A commit that only touches plans (every named path, or with none every tracked change, a `docs/plan/` `.md` file: new,
edited, moved) needs no check (the user, 2026-12-20 and 2026-12-21): `commit.sh` skips `make check` itself and runs
only `plan.py lint` and `links` (half a second), and skips `make tidy-push` too while every commit not yet pushed only
touches plans. Named paths are committed alone (`git commit --only`): what another task staged stays out.

## Worktrees

Parallel tasks may run in a git worktree on a short-lived task branch (a "lane"), without asking. `tools/lane.sh`
does the steps, from the main folder:
1. `tools/lane.sh start NAME`: branch `NAME` and worktree `../msr-NAME` from the local `main` (never `origin/main`: that
   can be commits behind, and a plan it needs can look unimplemented there). Work and commit there.
2. `tools/job.sh start finish-NAME -- tools/lane.sh finish NAME [SCENARIO...]`, then `tools/job.sh wait finish-NAME 100`, again while it exits 124:
   rebases on `main`, runs `make`, `make check` and the lane's scenarios in the worktree, fast-forwards `main`, builds in
   the main folder (the user play-tests there), removes the worktree and the branch. On a conflict it stops and lists the
   files: fix and `git add` them, then `finish` again. Any other stop leaves `main` as it was too; only a failed build in
   the main folder comes after the merge. If it says the merge would touch uncommitted changes in the main folder: ask.
3. Opus and Fable models: `tools/lane.sh push [TAG]` (`make tidy-push`, then the push), once for several finished lanes.

`tools/lane.sh list` shows the lanes: commits ahead, clean or dirty, running jobs. One `finish` or `push` runs at a time.
