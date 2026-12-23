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

## Trial (2026-12-23, in the lane `building-normal-maps`, not merged)

Built: `relief()` and `bake_normals` (`tools/blender/models/common.py`), `tools/blender/normal_maps.py` (bakes
`<name>_n.png` beside the texture; the textures and `.md3` files stay as they are, it refuses a mesh whose UVs moved),
`Lighting::NormalReach` (the fade, 25 to 40 m), the maps of the three buildings. No painted shading lowered: nothing
looked too dark. The ambient light darkens the slopes evenly (the atlas's pieces lie any way round) and by their true
size, not divided by `NORMAL_SCALE`.

The agent's look at the shots (`tests/out/building-normal-maps/compare-*.png`, without | with; the user judges):

* `order_wall`: a clear gain in the sun at 2 m (edges catch the light on the sun's side), its fieldstone foot also at
  10 m. In the shade only a trace.
* `stone_church`: some gain, soft: a brick is about 4 texels high, the relief is as blurred as the paint.
* `izba`: hardly any: its logs are round in the mesh already, only the log ends turn a little lumpy.
* At 30 m no difference on any of them.

Cost, AMD Renoir, 1920x1080, VSync off, no window (`SDL_VIDEO_DRIVER=offscreen`), the same build with and without the
`_n.png` files, alternating, 3 runs each, standing about 2 m before the building (GPU ms, the runs' range):

| Spot | Decor without | Decor with | Frame without | Frame with | FPS without | FPS with |
|---|---|---|---|---|---|---|
| castle wall | 2.09 to 2.14 | 3.07 to 3.28 | 5.15 to 5.25 | 6.09 to 6.44 | 179 to 186 | 149 to 153 |
| church | 2.45 to 2.56 | 3.72 to 3.81 | 6.50 to 6.81 | 7.63 to 7.98 | 139 to 146 | 117 to 121 |
| izba | 2.55 to 2.60 | 3.77 to 4.06 | 6.51 to 6.67 | 7.86 to 8.14 | 132 to 140 | 115 to 121 |

* About 1.0 to 1.3 ms with a wall filling the view: past the 1 ms the trial was allowed, so not merged. Mostly the
  tangent frame worked out per pixel, not the texture read (tried without each). Walking away from the wall
  (`tests/bench/walls.txt`, 2 runs, before the flat texels were skipped): 0.0 to 0.2 ms on average.
* Memory (worked out, not measured: 4 bytes a texel with mipmaps): 5.6 MB each for the izba and the wall, 22.4 MB for
  the church. All buildings would be that again for every texture they have.

Ideas for the cost: tangents in the mesh instead of per pixel; the decor drawn nearest first, so hidden walls are not
shaded; the maps only where they show (brick, fieldstone), not on logs.

## If bricks still look flat

Not in this plan: tiling detail maps (brick, log, plank) shared by all buildings, crisp from close by. They need a
second set of texture coordinates in the models, a material per surface and shader work: a draft of its own.

## Play-test

* `bin/game --play tests/play/building-normal-maps.castle.txt`: the castle wall from 2 m, the bricks and joints catch the
  sun from the right; walk back to 50 m and in again: the relief fades, no pop, no shimmer.
* `bin/game --play tests/play/building-normal-maps.txt`: the izba's logs, then left along the street to the brick church:
  nothing too dark. F3: the FPS near the walls.
