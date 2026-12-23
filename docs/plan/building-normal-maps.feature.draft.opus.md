# Normal maps for buildings: a trial on three, near the party only

Status: draft 2026-12-23, size M, needs nothing first.

## Idea

The user, 2026-12-23: building textures get normal maps, so that walls look less flat from close by; at a distance they
are off, the gain there being smaller than the cost.

## What is there (checked 2026-12-23)

* The lit shader reads a tangent-space normal map already (`Lighting::setNormalMap`, `mappedNormal` in
  `src/render/lighting.cpp`; the frame from screen derivatives, no tangent attribute needed), used by the terrain and
  the indoor walls (`<picture>_n.png`). Decor sets none.
* A building has one baked texture for the whole model (`common.bake_texture`: colour and ambient occlusion), 1024 or
  2048 px. A brick of the stone church (2048) is a few texels high: a map baked at that size is as coarse.
* The GPU limits the frame: `make bench` at commit eb1915a, village 10.23 ms GPU a frame, 3.83 of it Decor.
* The cost is mostly per screen pixel, so the near buildings are where it is paid; switching off far ones mainly stops
  shimmer and saves little.

## Plan

* A trial on three buildings: `izba` (logs), `stone_church` (bricks), `order_wall` (bricks, a fieldstone foot).
* The bake: `common.bake_texture` also writes `<name>_n.png` on demand, from the relief of the materials' patterns
  (logs, courses, joints), tangent space, u right and v up as `mappedNormal` reads it. The baked colour must not
  carry the same relief twice: compare, and lower the painted shading or the map's strength where it looks too dark.
  `ambientRelief` divides by `NORMAL_SCALE` (3.2, the slopes of `tools/textures/surfaces.py`): match that scale.
* Decor drawing: a model with an `_n.png` beside its texture sets it, any other draws as today.
* Distance: the map's strength fades to nothing over about 25 to 40 m (a new uniform; no hard cut, it would pop),
  past that the texture is not read. Tune by the shots and the benchmark.
* Shots for the user, with and without, by day with the sun along the wall: 2, 10 and 30 m from each of the three.
* `make bench` before and after on an idle machine, the numbers written here. Its spots must have a trial building in
  view, else add a spot. The maps' GPU memory too (uncompressed with mipmaps: about 5 MB at 1024, 22 MB at 2048).
* The user judges the trial. Good: the other buildings in a follow-up draft.

## If bricks still look flat

Not in this plan: tiling detail maps (brick, log, plank) shared by all buildings, crisp from close by. They need a
second set of texture coordinates in the models, a material per surface and shader work: a draft of its own.

## Play-test

* A play script before the izba, the church and the castle wall: from 2 m the logs, bricks and joints catch the sun, not
  flat; nothing looks too dark.
* Walk away to 50 m and back: the relief fades, no pop, no shimmer. F3: the FPS near the walls about as before.
