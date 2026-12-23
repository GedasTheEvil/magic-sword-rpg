# Tiling detail textures on buildings: crisp walls from close by

Status: draft 2026-12-23, size M, needs nothing first.

## Idea

The user, 2026-12-23, after plan [building-normal-maps](building-normal-maps.feature.md): the buildings look very well at
middle distance, but very blurry from near. Of the ways out the user picked shared tiling detail textures.

## Cause (estimated 2026-12-23)

One baked picture covers a whole building. Pixels per metre of surface, from the models' texture coordinates: the castle
wall about 60, the church 25, the izba 20, the duke's hall 10; the ground has 128 (512 px over 4 m). The normal maps have
the same resolution. Matching the ground with a bigger picture would take over 6000 px for the izba.

## Plan

* A trial on three buildings: `izba` (logs, planks, thatch or shingle), `stone_church` (brick, fieldstone, tiles),
  `order_wall` (brick, fieldstone); the user judges it, then the other buildings follow in this plan.
* A few small tiling pictures shared by all buildings, each a detail around neutral grey (it multiplies the baked
  colour) with its normal map: log, plank, brick, fieldstone, thatch, shingle or tile, plaster. About 256 to 512 px over
  1 to 2 m, procedural (`tools/textures/`), our own.
* Which detail where, and its direction (a log's grain runs along it): from the model's materials and pattern
  coordinates (`common.py`, the "pattern" UV layer). How it reaches the shader is the implementer's choice (a second set
  of coordinates and a material index in the vertices, or a projection in the shader with a mask).
* The joints must agree: a detail brick must not cross a baked joint. Either the detail carries only the grain and the
  pores inside a brick, or it lines up with the baked courses.
* Near only: full at 2 m, gone by about 10 to 15 m, no pop, no visible repeat at middle distance, where today's look
  stays (the user likes it).
* Cost: GPU ms and FPS near a wall and on the four benchmark spots, before and after; memory; load time.
* Shots with and without at 1, 2, 5 and 10 m.

## Play-test

* `bin/game --play tests/play/building-detail-textures.txt`: walk up to each of the three until the wall stops you: the
  surface stays crisp; no seams, no pattern that repeats visibly.
* Walk back to 15 m: the look of before, no pop on the way.
