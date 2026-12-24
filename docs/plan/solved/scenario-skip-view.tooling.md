# Scenario runs draw the 3D view only for a shot

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

No behaviour of the game changes: may be implemented without the user. What a scenario run proves does change a little
(see Risk), so its report should say it.

## Problem

A scenario draws every frame in software (llvmpipe, one thread), also the frames nobody looks at. The 32 kept
scenarios run 1,911 frames for 119 shots. In a town a frame is dear: order-town run alone on 2026-12-24 (beside the
usual lanes) took 14 s for 63 frames at Kernavė's edge and 36 s for the load of Ritterburg with 31 frames, and was not
through after 100 s; it is 26 lines long. This is why the scenarios are the longest part of a push (455 s of the last
logged one) and why the town ones hit the 120 s limit
([scenario-timeout-rerun](scenario-timeout-rerun.tooling.md) treats the symptom).

## Plan

* In a scenario run, `Exploration::drawView` (`src/game/exploration.cpp`) clears the view instead of `DrawScene`, the
  rain and `SunOpen`, unless the frame is needed. Needed: a `shot` is pending (`gRun.pendingShot`, set in
  `beforeEvents`, so known before the draw), a quick save or its picture is taken this frame, or it is one of the
  first 2 frames after the game starts or a map is entered (every map is still drawn at least twice, so a missing
  model or a GL error shows).
* The question is one function, `Scenario::wantsView()`: always true outside a scenario run, for `--play` and for
  `--bench`.
* The interface (party bar, talk, character screens) is drawn every frame as now: it is cheap, and its layout serves
  clicks.
* `SCENARIO_DRAW=all` draws everything, for a hunt after a drawing fault.
* First check that no rule depends on the drawing: `Fight` and `Villagers` go to `DrawScene` as non-const
  (`src/game/world_scene.h:135`). What their `draw` writes (poses, caches) must not feed `update`; if something does,
  move it to `update` or keep that part.

## Must not change

Every `expect` result and the tick numbers in `result.txt`; the game, `--play`, `--bench`, `--shot`.

## Check

* All kept scenarios with `SCENARIO_DRAW=all` and without: `result.txt` the same line by line.
* The shots of both runs compared: equal, or only the sun's glare differs (it eases over about 0.3 s, `easeGlare`;
  then draw also the frames of the last 0.5 s before a shot, or let the glare settle at once).
* The seconds of order-town, slavic-town and the whole set before and after, here.

## Saves

By the frame counts nine of ten 3D frames; the map loads stay. Every push, every lane's scenarios and every
`done-check`. Coming towns, forts and quests all bring scenarios that walk through towns.

## Risk

Medium: a crash that needs many drawn frames (an animation's end, a death) is no longer met by chance. The play-tests,
`make bench` and `SCENARIO_DRAW=all` before a release cover it.

## Done

2026-12-24. As planned, but:

* The animations did depend on the drawing: `Fight::draw`, `Villagers::draw` and `drawStanding` stepped the clips. That is
  `PoseScene` now, called on every frame, drawn or not; the draws are const.
* Drawn besides the shots and the saves' pictures: the first 3 frames on a map, one frame a second of game time, and
  the last 2 s before a shot when the sun is in view (the glare measures the depth and eases in).
* The rule is `script::viewNeeded` (unit test), asked through `Scenario::wantsView`.

All 47 kept scenarios, before and after on the same tree beside another lane's jobs (load average 12 to 15, 9 at once):
454 s -> 209 s, 2,795 -> 871 CPU seconds. The slowest alone in the set: promotion-quests-bear 165 s, order-town 158 s, slavic-town
146 s before; coach 31 s after. By themselves: banya 107 -> 13 s, coach-walk 109 -> 23 s. All 135 shots are pixel-identical, every `result.txt` the same line by line.
