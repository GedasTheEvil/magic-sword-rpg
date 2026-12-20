# Orphaned Xvfb servers: baseline lock leak, reap finds and kills them

Status: solved 2026-12-20. Was: draft 2026-12-20, size S, needs nothing first.

## Problem

On 2026-12-20, 22 orphaned `Xvfb` servers (parent `systemd`, up to 5 days old) had piled up from agents' headless runs
([stuck-processes.md](../../stuck-processes.md#orphaned-xvfb-servers)). An `xvfb-run` killed before its cleanup leaves its
`Xvfb` behind. They broke two tools:

* `tools/baseline.sh` takes its lock on fd 9 (`lock()`, then `flock -s 9` while CMD runs) and runs CMD with fd 9 open:
  every child inherits it, so an `Xvfb` started under CMD that outlives it holds `tmp/baseline.lock` forever. Every
  later run waits 600 s and dies "the baseline is busy".
* `tools/run_scenarios.sh` uses fixed displays (`xvfb-run -n $((300 + i*3))`); an orphan on one of them made a
  scenario hang to its timeout (exit 124) under `make test`.

`tools/job.sh reap` does not list them.

## Plan

* `baseline.sh`: run CMD with fd 9 closed in the child (`bash -c "$1" 9>&-`, `"$@" 9>&-`); the script's own shell
  keeps the shared lock while it waits. Test in its test file (or a new `tools/baseline_test.sh` stage in
  `make check`): a CMD that leaves a `sleep` in the background does not keep the lock (`flock -n` on the lock file
  succeeds after the script returns).
* `job.sh reap`: also list every `Xvfb` of the user whose parent is not `xvfb-run` (an orphan: no run owns it), with
  its display and age; `reap --kill` kills them. Never an `Xvfb` with a live `xvfb-run` parent (another agent's run).
  Its tests (`REAP_ONLY` style) cover both.
* `run_scenarios.sh`: before a scenario, if its fixed display is taken (`/tmp/.X11-unix/X<n>` or `/tmp/.X<n>-lock`
  exists), fail at once with "display :N in use (an orphaned Xvfb? tools/job.sh reap)" instead of hanging to the
  timeout.
* [stuck-processes.md](../../stuck-processes.md#orphaned-xvfb-servers): replace the hand-written find/kill loop with
  `tools/job.sh reap --kill`; drop the "reap does not list them yet" line in Finding leftovers.
