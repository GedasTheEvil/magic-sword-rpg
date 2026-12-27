# Long jobs are waited for in the background, not polled

Status: solved 2026-12-27. Was: draft 2026-12-27, size S, needs nothing first.

From the friction check of 2026-12-27 (transcripts since 2026-12-22).

## Problem

Waiting is where the agents' time goes: 108 of about 155 hours of tool time were `tools/job.sh wait` (summed over agents that ran side by side). 1,308
of 3,370 waits came back with "still running", and the agent asked again. Every such round sends the whole conversation once more: 291 million tokens of
context read again for no news. Only 222 waits ran in the background, where the harness wakes the agent once, at the end. The rule is in AGENTS.md but
reads as the exception.

## Plan

* `job.sh` remembers how long each kind of command took (`make check`, `lane.sh finish`, `commit.sh`, `lane.sh push`, a Blender script). `start` prints it: "usually 4 min, up
  to 12: wait with run_in_background, `tools/job.sh wait NAME 590`".
* `wait` in the foreground on a job whose usual time left is over 100 s says so at once and exits 124 instead of holding the shell.
* AGENTS.md, "Waiting for a long command": the background first, the foreground for what ends within 100 s.
* Find out first whether a subagent is woken by its own background command. If not, subagents keep the foreground wait.

## Check

* `tools/job_test.sh`: the kinds, the printed time, the early 124. After a week `tools/friction_report.py` with a new row: waits, those that came back
  "still running", their share.

## As built

* Kinds (`set_kind` in `tools/job.sh`): `make check`, `lane.sh finish`, `lane.sh push`, `commit.sh`, `push_check.sh`,
  `release_scenarios.sh`, `blender <script.py>` (a `--python` run of `render.sh` or `blender`). The last 20 runs that
  ended with exit 0, in `tmp/jobs/times`; usual is their median, "up to" the longest. No history: nothing is said. The
  jobs from before this plan are not read in. Other Python tools that start Blender (`portraits.py`, `interiors.py`,
  `normal_maps.py`) have no kind: their times depend on the arguments.
* The early 124 comes only once per job: the next foreground wait really waits. A subagent with nothing else to do stays
  in the foreground, and an early 124 on every call would have it asking without a pause. It also keeps `lane.sh`'s own
  wait loop working, unchanged.
* Foreground or background: `job.sh` cannot tell, so SECONDS up to 100 is a foreground wait, over 100 a background one.
* The cap of 590 s is now 3600 s. It was there to stay under the Bash tool's 600 s, which is the limit of a foreground
  call only (tried: a background command of 640 s ended by itself).
* A subagent with calls still to make is told that its background command ended (tried with `sleep 20`). Not tested:
  whether one that ended its turn is woken; AGENTS.md keeps the foreground wait for a subagent with nothing else to do.
* `tools/friction_report.py` has the row "Job waits". Since 2026-12-22, before this plan: 2546 waits, 213 in the
  background, 1015 came back still running (40%). The comparison after a week is still to do.
* Also updated: docs/plans.md (delegation brief), version-control.md, testing.md, the header of
  `release_scenarios.sh`, glossary ("job kind").
