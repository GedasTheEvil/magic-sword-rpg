# Stuck processes

Ways an agent's shell or game run hangs, and how to avoid them. Add each new case you hit.

## Waiting for a long command

Run a long command (`make check`, `make test`, a build in a worktree) as a job and wait for it in the background: the
harness says when it ends, once. Each foreground wait that comes back "still running" sends the whole conversation
again (plan wait-in-background). `tools/job.sh` (plan wait-job-tool):

```
tools/job.sh start check -- make check     # detached; log, pid, exit code in tmp/jobs/check/ of the main folder
tools/job.sh wait check 3600               # with run_in_background: at most an hour; exits with make's code
tools/job.sh wait check 100                # in the foreground: at most 100 s
tools/job.sh status                        # every job: state, age, log lines; `log check 40`: its last lines
```

`wait` exits 124 when the deadline comes first (it prints the age and the log's last line; call it again or do other
work) and 125 when the job died without an exit code (`kill -9`, the machine slept). The exit code is written on
success, failure and a kill, so a wait always ends. `stop NAME` kills a job; `clean` drops finished ones older than a
day. Agents' other scratch files (logs, crops) go to the main folder's `tmp/` too (ignored by git).

`start` of a kind whose times are kept (`make check`, `lane.sh finish` and `push`, `commit.sh`, `push_check.sh`,
`release_scenarios.sh`, a Blender script) prints "usually 4 min, up to 12 min": the median and the longest of its last
20 successful runs (`tmp/jobs/times`; no history, no line). The first foreground wait (100 s or less) on a job that
usually has over 100 s left does not wait: it says so and exits 124. The next one waits, for who has nothing else to do
(and for `lane.sh`, which waits in a loop of its own). A wait over 100 s is taken as a background one: the shell cuts a
foreground call off after 120 s anyway.

A subagent is told that its own background command ended while it still has calls to make (seen 2026-12-27). Not
tested: whether one that ended its turn is woken; so with nothing else to do it waits in the foreground.

Never write an `until`/`while ... sleep` loop: the project's Bash hook (`tools/hooks/no_wait_loops.sh`) blocks it
(a heredoc's body is not checked). The 243 loops in the transcripts (2026-11-15) got stuck in four ways:

1. The marker only comes on success: `make check > log && echo done >> log`, or a grep for `passed`. A failed run
   never writes it.
2. `pgrep -f "<pattern>"` also matches the shell that runs it, because the loop's own command line holds the pattern.
   `until ! pgrep -f "make check"; do sleep 3; done` never ends.
3. The pid or file belongs to something else: a worktree removed under the loop, a log path reused by the next run.
4. No deadline. And a foreground command that hits the Bash tool's timeout is moved to the background, not killed: the
   loop runs on for hours.

`cmd | tail -n N` prints nothing until `cmd` ends. An empty output during a 15-minute `make check` is normal, not a
hang. To follow progress, read the job's log (`tools/job.sh log NAME`).

## The game and the model viewer

`bin/game` ends on SIGTERM only between frames (SDL turns it into a quit, as the window's close button; not while it
loads). It plays sound, so an agent's run must be silent too: `--no-sound` (`--shot` and scenario runs imply it). Run it as
`xvfb-run -a timeout -k 5 N bin/game ...`, with `timeout` inside `xvfb-run` (outside, it kills only the wrapper and
the game lives on). `--shot` sets `SDL_VIDEO_DRIVER=x11` itself; any other headless run sets it by hand (SDL3 prefers
Wayland, and `WAYLAND_DISPLAY` outlives `xvfb-run`: without the driver the window opens on the desktop). The same for
`bin/model-viewer` without `--shot`.

## Orphaned Xvfb servers

`xvfb-run` starts an `Xvfb` server and stops it when its command ends. When `xvfb-run` itself is killed (SIGKILL, a
job stopped, a shell the Bash tool dropped), its cleanup does not run and the `Xvfb` lives on, its parent now
`systemd`. On 2026-12-20, 22 of them had piled up over five days of agent runs (the oldest 5 days, the newest
minutes). They use little memory but break two things:

* **`tools/baseline.sh` always "busy"**: an `Xvfb` started by a command under `baseline.sh` inherits its lock (fd 9 on
  `tmp/baseline.lock`) and holds it for as long as it lives. Every later `baseline.sh` waits 600 s and fails with "the
  baseline is busy". Two orphans held it for over 2 hours; agents worked around it with private baselines.
* **Scenarios hang**: `tools/run_scenarios.sh` gives each scenario a fixed display (`xvfb-run -n 300+3i`). An orphan
  on that display (they were on `:300`, `:301`, `:302`) made a scenario hang until its timeout (exit 124, "the game
  ended before it ran"), while the same scenario passed when run by hand with `xvfb-run -a`.

Find and kill them (an `Xvfb` whose parent is not `xvfb-run` belongs to no run; one with a live `xvfb-run` parent is
another agent's run and stays):

```
tools/job.sh reap            # lists them with display and age; `reap --kill` kills them
fuser -v tmp/baseline.lock   # who holds the baseline lock (baseline.sh closes fd 9 for CMD now: no Xvfb should)
```

`tools/run_scenarios.sh` fails at once with "display :N in use" when a scenario's fixed display has a socket but no lock (`xvfb-run -a` skips only a locked one).

Signs to check for them: a `baseline.sh` "busy" with no other baseline running, a scenario that times out under
`make test` but passes by hand, `pgrep -c -x Xvfb` well above the runs you know of.

## Finding leftovers

Before you report that nothing is running, and before you remove a worktree, run:

```
tools/job.sh reap            # lists; `reap --kill` kills them
```

It lists the wait loops in agent shells older than 15 minutes, every process whose working directory is a removed
worktree (`readlink /proc/<pid>/cwd` ends in `(deleted)`), and running jobs whose folder is gone. All of them belong to
finished work. The game and the viewer: `ps -u "$(id -u)" -o pid,etime,args | grep -E 'bin/(game|model-viewer)'`.
It also lists orphaned `Xvfb` servers ([Orphaned Xvfb servers](#orphaned-xvfb-servers)).
