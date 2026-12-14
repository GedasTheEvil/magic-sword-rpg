# Realistic shadows from the lights and the sun

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs nothing first.

## Idea

Shadows as dungeon-crawl draws them (its plan model-shadows, Options > Graphics > Shadows: Realistic), indoors and
out (user, 2026-12-13). What is here: `src/render/shadow_maps.*` came over with the engine (a cube map of the
distances to the models round each of the nearest casting lights, `MAX_SHADOWS` 6, `LightDef::shadow`), but nothing
calls `ShadowMaps::setEnabled(true)` and there is no Options screen: no shadow is drawn. The sun (plan
outdoor-lighting, `world/daylight.*`) casts none; that plan left a directional map to its own plan: this one.

## Plan

* **Indoors**: switch the point-light maps on; check the torches, braziers and the party's light cast the models'
  shadows on floors and walls as in dungeon-crawl (copy its fixes from its solved model-shadows plan if any were
  left behind in the fork).
* **The sun**: a directional shadow map (orthographic, fitted to the view's near part; cascades if one map is too
  coarse over the view distance: two or three, the far one coarse). Casters: the models (trees, rocks, the village
  buildings, monsters, decor); the terrain itself where cheap (hills shading valleys at a low sun), else leave it out
  and say so. Receivers: terrain, water, models. Soft edges (PCF), no acne or peter-panning on the slopes.
* The sun's shadows follow `Daylight::sunDir`, so plan [time-of-day](../time-of-day.feature.draft.opus.md) moves them
  with no extra work; they fade out as the sun sets (no shadow at night, or a faint moon one: implementer's choice).
* Always on, no switch (user, 2026-12-14: "enabled by default, no need for a flag"); scenarios and `make shot` draw
  them too (no test compares pictures).
* Cost: llvmpipe in the scenario runs is slow; watch `SCENARIO_TIMES` (dungeon-crawl's
  `docs/performance-testing.md` says how). The village street (many buildings) is the worst case outdoors.
* Unit tests for the GL-free parts (the light's view and projection fit to the frustum, cascade splits).

## Implemented

* **The sun**: `SunShadow` (`src/render/sun_shadow.*`, GL-free, unit tested) fits 3 cascades over the view's depth
  (to 12, 40 and 120 m; the last fades out over its last 20 m), 1024 x 1024 each in one depth array texture. Each covers
  its frustum slice's bounding sphere (the same size as the view turns), seen from a sun view anchored in the world,
  its middle snapped to whole texels: the shadows stay put as the party walks and turns. `ShadowMaps::renderSun`
  draws the casters into them (slope-scaled polygon offset); the world shader reads the first cascade a fragment lies
  in, 4 taps with the hardware's 2 x 2 compare, the lookup started 1.5 texels off the surface along its normal. The
  shadow takes the sun's term only: the sky's ambient stays. Casters: the decor models (houses, trees, rocks) and the
  monsters within 160 m of the party, behind it too (`CaptureCasters` in main, `Fight::castShadows`), and the ground's
  chunks (`TerrainView::castShadows`, sun only): the hills shade the valleys at a low sun. Receivers: everything lit
  (ground, water, models, their own other parts). Strength follows `sunDir`'s height (`SunShadow::strength`): none at
  the horizon, full from about 9 degrees up, so plan time-of-day fades them at dusk; no moon shadow.
* **Lamps**: the ported cube maps switched on and rescaled to metres (range 20 m round a point 4 m ahead of the eye).
  The flames (torch, brazier, lamp: `LightDef::shadow` 1) and the indoor map's own lights cast. A lamp's own model
  casts nothing in its light (its sphere holds the light: the torch's bracket blacked out a wedge of wall under each
  torch), and a lamp with no caster in reach gets no map. 4 taps per lookup instead of 8 (cost). No party light exists
  yet to cast from. Indoor maps have no monsters yet: indoors the decor casts (a brazier shading a torch behind it).
* Cost on llvmpipe at 1280 x 720 (no GPU, the tests' renderer), 200 frames: the village 68 s before, 81 s after; the
  test dungeon 6.6 s before, 12 s after (its torches cast on each other's lights). A GPU does not notice.

## Play-test

* `bin/game --play tests/play/realistic-shadows.txt` (the village street, afternoon sun in the south-west): houses and
  trees cast shadows on the ground away from the sun (north-east); walk and turn past a house: its shadow stays put,
  no flicker, no stripes on the slopes or the walls.
* `bin/game --play tests/play/realistic-shadows.monsters.txt`: the rats running at you have small shadows under them.
* `bin/game --play tests/play/realistic-shadows.dungeon.txt`: the torches light their walls as before (no dark wedge
  under them); walk north to the hall's brazier, look at it from the corridor with a torch behind it.
