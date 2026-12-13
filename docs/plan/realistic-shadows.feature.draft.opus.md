# Realistic shadows from the lights and the sun

Status: draft 2026-12-13, size L, needs nothing first.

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
* The sun's shadows follow `Daylight::sunDir`, so plan [time-of-day](time-of-day.feature.draft.opus.md) moves them
  with no extra work; they fade out as the sun sets (no shadow at night, or a faint moon one: implementer's choice).
* A switch: a command-line flag (`--shadows off|on`, on by default) until an Options screen exists; scenarios and
  `make shot` keep their pictures stable (pick the default for them on purpose).
* Cost: llvmpipe in the scenario runs is slow; watch `SCENARIO_TIMES` (dungeon-crawl's
  `docs/performance-testing.md` says how). The village street (many buildings) is the worst case outdoors.
* Unit tests for the GL-free parts (the light's view and projection fit to the frustum, cascade splits).

Open: the terrain as a caster (cost); a moon shadow; the flag's name until an Options screen.

## Play-test

* (outdoors, the village street at the afternoon sun) trees, houses and the party's foes cast shadows on the ground,
  away from the sun; walk past a house: its shadow stays put, no flicker or stripes on the slopes.
* (the test dungeon) a torch throws a monster's shadow on the wall behind it.
* `--shadows off`: as before.
