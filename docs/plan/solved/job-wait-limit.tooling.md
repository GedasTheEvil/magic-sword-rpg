# job.sh wait: a deadline that fits the agent's shell limit

Status: solved 2026-12-22. Was: draft 2026-12-22, size S, needs nothing first.

## Problem

From the friction analysis of 2026-12-12 to 2026-12-22 (the user, 2026-12-22): 119 commands ran into
the shell's time limit and were moved to the background, 81 of them a `tools/job.sh wait`. Most were in subagents, whose
shell stops waiting after 120 or 180 s whatever the call asks for, while [plans.md](../../plans.md) tells them
`wait check 590`. Each costs a turn and leaves a second waiter behind. [stuck-processes.md](../../stuck-processes.md) has it
right (100 s, 590 only with `run_in_background`), but agents follow plans.md, which they read first.

## Plan

* plans.md: the brief for an agent says `start`, then `wait NAME 100` again as needed, or `run_in_background` with 590.
* `job.sh wait` says at its start, when SECONDS is over 110, that a foreground call is cut off sooner.
* AGENTS.md's line on waiting names the 100 s.

## Check

* `tools/job_test.sh`: the note appears over 110, not at 100.
* `tools/friction_report.py` counts waits moved to the background; compare in the next analysis.
