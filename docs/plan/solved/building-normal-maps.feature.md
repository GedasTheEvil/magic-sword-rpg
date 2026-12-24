# Normal maps for buildings, near the party only

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-23, size M, needs nothing first.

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

## Trial (2026-12-23)

On `izba`, `stone_church` and `order_wall`. Built: `relief()` and `bake_normals` (`tools/blender/models/common.py`),
`tools/blender/normal_maps.py` (bakes `<name>_n.png` beside the texture), `Lighting::NormalReach` (the fade, 25 to 40 m).
No painted shading lowered: nothing looked too dark. The ambient light darkens the slopes evenly (the atlas's pieces lie
any way round) and by their true size, not divided by `NORMAL_SCALE`. It cost 1.0 to 1.3 ms of GPU before a wall, past
the 1 ms allowed, so it was not merged.

## All buildings (2026-12-23)

The user on the trial, 2026-12-23: "Looks good! especially the castle and wall. Implement for all buildings".
This replaces the trial's scope and its 1 ms stop. Every texture in `media/textures/decor/buildings/` (39) has a map, and
the village's `palisade` and `palisade_gate`; no building is left out. Trees, props, fences and creatures have none.
`tools/media_check.py` (in `make check`) fails on a building without a map.

**Cost.** The dear part was not the maps: the lit shader's `discard` (cut-out hair) kept the GPU from skipping hidden
pixels early, for every model. Now a second program has it, used only for the cut-out materials; and the decor is drawn
nearest first. Tried and dropped: tangents in the mesh (0.1 ms). AMD Renoir, 1920x1080, VSync off, no window
(`SDL_VIDEO_DRIVER=offscreen`), main at a2fb4bc (no maps) against this, alternating, 3 runs each, the runs' range:

| Spot | Decor GPU ms before | after | Frame GPU ms before | after | FPS before | after |
|---|---|---|---|---|---|---|
| village | 3.88 to 5.02 | 4.01 to 5.43 | 8.88 to 10.67 | 9.28 to 10.69 | 98 to 104 | 105 to 107 |
| forest | 4.68 to 4.81 | 3.69 to 4.36 | 9.28 to 9.41 | 5.21 to 8.33 | 107 to 109 | 118 to 120 |
| hills | 3.38 to 3.69 | 3.41 to 3.59 | 7.85 to 8.48 | 7.53 to 7.96 | 109 to 111 | 122 to 123 |
| dungeon | 0.00 to 0.00 | 0.00 to 0.00 | 4.21 to 4.27 | 3.86 to 3.92 | 187 to 187 | 192 to 194 |
| near the castle wall | 1.99 to 2.00 | 1.32 to 1.34 | 5.00 to 5.03 | 4.28 to 4.36 | 187 to 190 | 219 to 220 |
| near the church | 2.33 to 2.39 | 1.88 to 1.91 | 6.31 to 6.39 | 5.48 to 5.57 | 147 to 148 | 170 to 172 |
| near the izba | 2.55 to 2.75 | 2.62 to 2.98 | 6.51 to 6.78 | 6.29 to 6.81 | 141 to 142 | 147 to 148 |

The near spots stand about 2 m before the wall.

**Memory.** The game compresses a map while it loads it to two channels (BC5, `src/render/bc5.*`; z worked out in the
shader): 1 byte a texel. Worked out, with mipmaps: 75 MB for all 41, were all on one map (uncompressed four times
that). Against the uncompressed map a pixel differs by 12 of 255 at most, under 0.7 on average. The PNGs: 57 MB.

**Load time** (start to first frame, 5 runs, warm): Kernavė 1.52 s before, 1.17 s now; Pagirys 1.41 s before, 1.16 s
now. The maps alone added 0.9 and 0.5 s; the decor's pictures are now decoded side by side (`TextureBatch`, forked from
dungeon-crawl, was never opened here).

**Looks.** Every building shot at 2 to 3 m from the front and from its right corner at 11:00, eight at 15:00 too: no
seams, no inverted relief. Sawn log ends stay flat (`along`), the logs' grain was halved to 0.01 m (dark specks where the
light rakes). With the maps taken away, 20 pictures (Pagirys by day and night, the forest, Kernavė, the test maps, the
test dungeon, the bog cave, the character's doll) are the same as main's to the pixel. Walking from the castle's wall to
52 m: the maps' effect sinks evenly, zero from about 40 m; from frame to frame the picture changes no more than without
maps from 28 m on.

**Other changes.** The church's shield over the door bears the Order's documented mark (`order_castle.shield`), not a
plain cross. `guild_earth`: its script had moved on from the committed model (the front's edge boards, up to 0.63 m), so
model and texture were exported again with the map. `content/maps/test/test-buildings/`: every building in rows.

## If bricks still look flat

Not in this plan: tiling detail maps (brick, log, plank) shared by all buildings, crisp from close by. They need a
second set of texture coordinates in the models, a material per surface and shader work: a draft of its own.

## Play-test

* `bin/game --play tests/play/building-normal-maps.txt`: all buildings in rows on a test map, at 11:00: walk along them,
  close to walls and roofs: nothing lumpy, too dark or lit from the wrong side.
* `bin/game --play tests/play/building-normal-maps.castle.txt`: the castle wall from 2 m, the bricks and joints catch the
  sun from the right; walk back to 50 m and in again: the relief fades, no pop, no shimmer. F3: the FPS near the wall.
* `bin/game --play tests/play/building-normal-maps.church.txt`: the Order's church; over the door the shield with the
  Order's mark (a cross with a longer foot, in a ring).
