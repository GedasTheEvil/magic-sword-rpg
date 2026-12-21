# Version control

Git in this repo. What an agent may do without asking (commits, worktrees) and what it must ask for:
[AGENTS.md](../AGENTS.md#git).

## Branches and commits

Trunk-based: `main` is the only long-lived branch and the only one that gets pushed. Run `make check` before each
commit. Opus and Fable models push `main` without asking, from the main folder only: after a commit there, or after step 2
below. Before a push, `make tidy-push` tidies every caller of a changed header (cached, so a source already tidied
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

Parallel tasks may run in a git worktree on a short-lived task branch, without asking. Start it from the local
`main` (`git worktree add -b <task> ../<task> main`), never `origin/main`: that can be commits behind, and a
plan it needs can look unimplemented there. When the task is done:
1. Rebase the task branch onto `main` (no need to ask), fix conflicts, rerun `make`, the style checks and the
   tests there.
2. Merge it into `main` in this main folder, not in the worktree: the user play-tests here. If the merge would
   touch files with uncommitted changes in the main folder, stop and ask.
3. Rebuild here (`make`), then remove the worktree and delete the task branch.
4. Opus and Fable models: `make tidy-push`, then push `main` from here.
