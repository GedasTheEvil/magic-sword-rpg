# Performance measurement: on-screen FPS counter and frame-time tools

Status: draft 2026-12-21, size M, prio medium, needs nothing first.

## Idea

The user's ask (2026-12-21): tools to measure the game's performance, first a visual FPS counter. The numbers decide
the follow-up drafts (draw-distance, mipmap-audit, shadow-distance, far-lod): measure first, then cut where it pays.

## Plan

* On-screen counter, toggled by a key (and a `--fps` flag): FPS and frame time in ms (average and worst over the last
  second), small, in a corner, in the shared UI look (`src/render/ui_draw.h`, [ui.md](../ui.md)). Off by default.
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
