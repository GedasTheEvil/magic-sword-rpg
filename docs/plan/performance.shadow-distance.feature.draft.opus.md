# Shadow draw distance: the sun's cascades and light shadows reach only as far as they pay

Status: draft 2026-12-21, size M, prio low, needs [perf-tools](solved/perf-tools.tooling.md) first.

Postponed 2026-12-22 (the user): Pagirys village runs at 62 to 80 FPS with VSync off, not an issue yet. Raise again when
a spot stays under 60 FPS, or measure again after the first new town.

Baseline 2026-12-22 (`make bench`, commit 9c95172, 1920x1008, AMD Renoir; FPS, CPU ms, GPU ms): village 63.4, 15.39, 9.12;
forest 74.8, 12.94, 8.48; hills 103.7, 8.02, 7.15; dungeon 183.1, 1.75, 5.23.
Sun shadows 719 draws, 3.13 ms CPU, 2.42 ms GPU in the village; 622 draws, 1.84 and 1.85 ms in the forest.
About 4 to 5 ms of the CPU time in village and hills is a wait: [skin-buffer-stall](solved/skin-buffer-stall.bug.md).

Measured again 2026-12-26 with all five towns done (8ffc9e93, same window and GPU, idle machine; FPS, CPU ms, GPU ms):
village 115, 7.57, 8.46; forest 131, 6.99, 7.44; hills 115, 6.33, 8.67; dungeon 201, 1.71, 4.90; medvegalis 120, 6.16,
8.23; belozersk 115, 6.19, 8.64; ritterburg 104, 7.34, 9.59. The slowest 5 % of frames stay under 11 ms (90 FPS), so it
stays postponed until a spot falls under 60. The GPU is the limit everywhere outdoors: sun shadows 1.9 to 3.1 ms, decor
1.6 to 3.7, ground 2.0 to 2.8.
First candidate then: the sun's cascades redraw every caster each frame. Keep the still ones' depth and draw only the
moving ones anew (the cascades follow the view, so each needs a margin and a redraw when the party or the sun leaves it).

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
