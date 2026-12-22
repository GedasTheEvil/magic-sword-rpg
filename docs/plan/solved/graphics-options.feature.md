# Options tabs: a Graphics tab for the display and quality settings

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size M, needs nothing first.

## Idea

The user's ask (2026-12-21): an options tab for graphics settings. Today Options is one page of 8 rows
(`rules/main_menu.h` OptionRow: sound, mouse, always run, full screen, resolution, brightness; design.md Main menu).
Split it into tabs and give graphics its own, the home of every quality setting the performance plans add
([perf-tools](perf-tools.tooling.md), [draw-distance](../draw-distance.feature.draft.opus.md),
[shadow-distance](../shadow-distance.feature.draft.opus.md), [far-lod](../far-lod.feature.draft.opus.md)).

## Plan

* Tabs on the Options page, in the shared UI look ([ui.md](../../ui.md)): Graphics, Sound, Controls (names the
  implementer's; ask the user if unsure). Left/Right steps a row as now; tabs by click and by a key pair (e.g. Q/E or
  Tab), focus keeps working by keys only. Apply and Back as now, over all tabs (Back drops every unapplied tab).
* Graphics tab: full screen, resolution, brightness (moved), plus new rows that exist in the engine today:
  * VSync on/off (`SDL_GL_SetSwapInterval`, now always 1 in `game/main.cpp`).
  * Texture filtering: anisotropy off/2x/4x/8x (`render/textures.cpp` MAX_ANISOTROPY, now fixed at the driver max
    up to 8); applied to loaded textures without a restart, or say "after restart".
  * Show FPS (off/on), once perf-tools has its counter (until then not shown).
* Rows the performance plans add later (each plan adds its own row here, no need to ask the user again): draw
  distance, shadow distance or quality, detail (LOD). Make adding a row one table entry: label, values, step, the
  Settings field.
* `Settings::Graphics` in `core/settings_ini.*` (new keys with defaults: old settings.ini files keep loading);
  command-line flags still win. Unit tests: tab switching, focus, step, Apply/Back across tabs, ini round trip.
* design.md Main menu: the tabs and the Graphics rows; glossary (Options tab); where-is-x row.
* ui-scale (draft) then lands its row on the Graphics tab too: note it there when this is implemented.

## Built

* Tabs Graphics, Sound, Controls; Q / E, Tab / Shift+Tab or a click. Options always opens on Graphics; a tab opens on
  its first row.
* A row is one entry in `OPTIONS` (`rules/main_menu.cpp`: tab, label, setting, steps) and its name in `OptionRow`. The
  page has room for 7 rows a tab at today's height (the unit test fails past it: then make the rows lower).
* `Settings::Graphics` (`[graphics]` vsync, anisotropy). Both apply at once: `setAnisotropy` goes over the loaded
  textures (`render/textures.*`). No command-line flags for them.
* Show FPS is left to [perf-tools](perf-tools.tooling.md): it has no counter yet.

## Play-test

* `bin/game --menu`, Options: tabs; Graphics holds full screen, resolution, brightness, VSync, texture filtering.
* Change anisotropy and VSync, Apply: the floor far away sharper or blurrier; restart: the values kept.
* Change a row, switch tab, Back: nothing changed.
