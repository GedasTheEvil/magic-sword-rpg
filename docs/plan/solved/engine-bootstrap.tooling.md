# Fork the dungeon-crawl engine, tools and docs into a first-person prototype

Status: solved 2026-12-11. Was: draft 2026-12-11, size L, needs nothing first.

## Problem

A new game (a first-person party RPG after Might and Magic 6 to 8, [design.md](../../design.md)) starts from an empty repo.
The dungeon-crawl repo (`~/Apps/game-dungeon-crawl`) has a working engine (SDL3, GL 3.3 core, MD3 models, audio
mixer, UI drawing), mature agent tooling (plans, checks, waits, hooks) and procedural Blender models. Its level and sim
code is a 2.5D side-scroller's and does not fit.

## Plan

* Copy the GL-free base (`src/core`), the MD3 model code (`src/model`, from `src/sim/model`, without the monster-kind
  clip lookup), the GL core path and drawing (`src/render`, with `ui_draw` and its GL-free layout in
  `src/core/ui_layout`), the audio mixer, the SDL window; `external/`.
* A first-person bootstrap `src/game/main.cpp`: a ground grid, a ring of reused monsters, WASD and mouse look, `--shot`.
* The model viewer, without the potion glass shells.
* The unit tests that cover the copied code; the level-bound cases dropped.
* The tools: `plan.py` (without the level play checks), `job.sh`, `baseline.sh`, `where.py`, `docs_check.py`, the
  hooks, the check, tidy and format scripts, the load gate, `code_map.py`, `move_src.py`, `friction_report.py`; the
  Blender scripts.
* The media: monster, character and item models with their textures and sounds, the fonts, one music track.
* The docs: AGENTS.md, development, plans, testing, modeling (and remodeling as history), UI, glossary, where-is-x,
  version control, stuck processes, design.
* Draft plans for what comes next: map format, scenario runner, data tables, party UI, outdoor lighting, first-person
  movement, the Blender MCP for this project.
