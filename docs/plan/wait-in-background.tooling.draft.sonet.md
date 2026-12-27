# Long jobs are waited for in the background, not polled

Status: draft 2026-12-27, size S, needs nothing first.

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
