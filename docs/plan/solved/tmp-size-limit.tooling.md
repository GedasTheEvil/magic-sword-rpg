# Keep tmp/ under 10 GB

Status: solved 2026-12-28. Was: draft 2026-12-28, size S, needs nothing first.

## Problem

The user, 2026-12-28: `tmp/` of the main folder is a cache and stays; it should only stay under 10 GB. It was 1.5 GB that day, 1.1 of it
`tmp/baseline`. Nothing watches its size.

## Plan

* `tools/tmp_size.sh`: the size of the main folder's `tmp/` (from a worktree too, found as `job.sh` does) and its largest entries. Over
  8 GB it warns, over 10 GB it says what to drop first. It exits 0 either way: a full cache never blocks a commit or a merge.
* It deletes nothing by itself. `--trim` does, only until the size is under 8 GB, in this order: finished jobs older than a day
  (`tools/job.sh clean`), `tmp/baseline` unless `tmp/baseline.lock` is held (`tools/baseline.sh` makes it again), then the oldest
  other entries. Never `tmp/jobs` by hand, never a folder of a running job, never `*.md` notes.
* `tools/lane.sh finish` runs the check (without `--trim`) at its end, so the warning shows up by itself.
* A test in the pattern of `tools/job_test.sh`, on a folder of its own with small limits set by variables: under, over, the order, the lock.
* Docs: development.md (tools), where-is-x.md.
