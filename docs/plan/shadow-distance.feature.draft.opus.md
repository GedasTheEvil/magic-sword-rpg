# Shadow draw distance: the sun's cascades and light shadows reach only as far as they pay

Status: draft 2026-12-21, size M, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

## Idea

Shadows (plan realistic-shadows: sun cascades in `src/render/sun_shadow.*`, light cube maps in `shadow_maps.*`,
terrain casters by range in `terrain_view.h`) are likely the most costly pass outdoors. Use
[perf-tools](solved/perf-tools.tooling.md) numbers to cut their reach where nobody sees the difference.

## Plan

* Measure the shadow pass alone at the benchmark spots; write the numbers here.
* Sun: tune the cascade split distances and the last cascade's far end; fade the shadow out before its edge.
  Casters: cull small decor from the far cascades (a grass tuft needs no shadow at 80 m).
* Lights: cube maps only for lights within a range of the party (beyond it the light shines without a shadow), and
  re-render a light's cube map only when something in it moved.
* A quality setting (shadow distance near/normal/far) on the Graphics tab ([graphics-options](solved/graphics-options.feature.md)). The tab is full (7 rows, perf-tools):
  make room first (`mainMenuLayout` in `src/rules/main_menu.cpp`: lower rows for an eighth, a scrolled list for more).

## Play-test

* Noon on open hills and dusk with long shadows: no visible shadow edge moving with the party.
* A dungeon room with several flames: shadows look the same, FPS higher than the numbers here.
