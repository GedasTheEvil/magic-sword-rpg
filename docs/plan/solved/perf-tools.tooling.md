# Performance measurement: on-screen FPS counter and frame-time tools

Status: solved 2026-12-22. Was: draft 2026-12-21, size M, prio medium, needs nothing first.

## Idea

The user's ask (2026-12-21): tools to measure the game's performance, first a visual FPS counter. The numbers decide
the follow-up drafts (draw-distance, mipmap-audit, shadow-distance, far-lod): measure first, then cut where it pays.

## Plan

* On-screen counter, toggled by a key (and a `--fps` flag): FPS and frame time in ms (average and worst over the last
  second), small, in a corner, in the shared UI look (`src/render/ui_draw.h`, [ui.md](../../ui.md)). Off by default.
* Frame-time breakdown: GPU timer queries (`GL_TIME_ELAPSED`, read a frame or two late, no stall) and CPU timers per
  pass: shadows (sun cascades, light cube maps), terrain, decor/models, monsters and villagers, water, sky, UI.
  Shown as a second level of the same overlay (press the key again). Draw calls and triangles per pass if cheap.
* Benchmark run: a headless or bounded command (e.g. `bin/game --bench <scenario or play script> --frames N`) that
  walks or turns a fixed path and writes per-pass min/avg/p95/max to `tests/out/bench/<name>.txt` (and CSV), so
  before/after numbers compare (`tools/baseline.sh`). Note: xvfb renders in software (llvmpipe): its numbers are
  only relative; real numbers come from the user's GPU run.
* A few fixed benchmark spots: a village, a forest (densest decor), open hills at noon (long sun shadows), a dungeon
  with several flames (light shadows).
* Write the user's first numbers into the follow-up drafts and say which one pays most.
* Docs: testing.md or development.md (how to measure), glossary (frame time, benchmark run), where-is-x.

## Check

* `bin/game --play tests/play/perf-tools.txt`, press the key: FPS and ms in a corner; again: per-pass times; again: off.
* Walk into the forest: the numbers move, the worst-pass row shows what costs.

## Done, and the choices made

* Key: F3, on every screen but the main menu (its Options row does it there); it steps off, FPS, passes, off. Show FPS
  is the last row of Options' Graphics tab, `show_fps` in settings.ini, written when F3 turns the overlay on or off;
  the second level is not kept between runs. `--fps` starts with it on. Over the main menu only the FPS lines show.
* Passes: exclusive (`FrameTimer::Scope`; every moment belongs to one), CPU and GPU, draw calls and triangles; also the
  game rules, the sun glare's depth read-back, the rest, the overlay itself and the swap's wait. No worst-pass row of
  its own: the costliest one is red. Off, a Scope and a draw count test one bool.
* Benchmark: `bin/game --bench SCRIPT` with no `--frames N`: the script's length is the path (1500 frames, 60 of them
  warm-up), cut after 25 s and marked so. `make bench` runs the four spots of `tests/bench/` and writes
  `tests/out/bench/summary.txt` ([development.md](../../development.md#performance)).
* The dungeon spot is the test dungeon's hall: the bat cave has one torch.
* Check without a play script (tooling): `bin/game --quick`, F3.
* Left: the user's first numbers. The runs so far were software rendering on a busy machine, so none is written into
  [draw-distance](../draw-distance.feature.draft.opus.md), [mipmap-audit](../mipmap-audit.feature.draft.sonet.md),
  [shadow-distance](../shadow-distance.feature.draft.opus.md) or [far-lod](../far-lod.feature.draft.opus.md): run
  `make bench` on the real GPU, then write them there and say which pays most.
