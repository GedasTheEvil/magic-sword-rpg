# tools/lane.sh: start and finish a worktree task in one step

Status: solved 2026-12-22. Was: draft 2026-12-22, size M, needs nothing first.

## Problem

From the friction analysis of 2026-12-12 to 2026-12-22 (the user, 2026-12-22): parallel worktree tasks
("lanes") are finished by hand, about 20 in these 10 days, most on two days (2026-12-20 and 2026-12-22).
Each finish is 6 to 10 commands: rebase, conflicts, build, checks, scenarios, merge, build, tidy, push, remove. On
2026-12-22 the hand work made two slips in seven merges: a worktree removed by force with an uncommitted change in it
(only a comment's wrapping, made again), a commit message overwritten (restored). Several lanes were also built twice,
in the worktree and again in the main folder.

## Plan

`tools/lane.sh`, the steps of [version-control.md](../../version-control.md#worktrees):

* `start NAME`: branch and worktree `../msr-NAME` from the local `main`.
* `finish NAME [SCENARIO...]`: refuses a dirty worktree; rebases on `main` (a conflict: stops, lists the files, and
  `finish` again goes on); there `make`, then `make check` and the lane's own scenarios (those its commits add or
  change) side by side; fast-forwards `main`; builds there; removes the worktree, never with `--force`, and its branch.
* `push`: `make tidy-push`, then the push, once for several finished lanes.
* `list`: each lane's branch, commits ahead, dirty or not, its running jobs.
* It never resolves a conflict, never amends a commit, never pushes a task branch. Slow steps go through `job.sh`.
* version-control.md names it; the steps there shorten to it.

## Check

* `tools/lane_test.sh` on a scratch repo, as `commit_test.sh` does: a clean finish, a dirty worktree refused, a conflict
  stopped and gone on with, a failing check leaves `main` untouched.
