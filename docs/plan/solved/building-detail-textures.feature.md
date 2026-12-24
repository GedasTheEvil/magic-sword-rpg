# Tiling detail textures on buildings: crisp walls from close by

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-23, size M, needs nothing first.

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

## The trial (2026-12-23)

On izba, stone_church and order_wall, three ways side by side in one build, stepped through with F7: **0** as before;
**A** a tiling grain over the baked picture; **B** as A, and brick, fieldstone, tiles and boards get sharp joints of
their own, lined up with the baked ones. All three the same from 14 m on. The user: "Looks great! This is the look I
want for all buildings", then: "It is "B" that looks the best. I want it". F7, 0 and A are gone from the game.

## As built: B for every building

All 41 buildings (38 more than the trial, with `palisade` and `palisade_gate`). No mesh and no colour picture changed.

* `tools/blender/detail_maps.py` writes `<name>.detail` beside the `.md3`: per triangle corner the layer (15 of them)
  and the place on its picture, from the same pattern coordinates the baked courses came from: that is why the joints
  agree. It refuses a script that no longer makes the committed mesh.
* Twelve pictures of 512 px with normal maps (`tools/textures/details.py`): wood, plank, brick, fieldstone, tile, plaster,
  the castle's net, moulded brick, shingle, straw, turf, cloth.
* Each brick, tile, shingle and board takes the baked colour at the middle of its cell, never past its face's edge; the mortar
  its material's colour, as weathered as the wall. Behind a pillar or a frame, where the bake is nearly black, a brick's
  brighter end counts, and it never gets much darker than what is around it.
* Fieldstones have no regular cell: `<name>_e.png` holds their distance to the joint, sharp when stretched.
* Full to 6 m, gone at 14 m (`Detail::FULL`, `GONE`). A program of its own (`DETAIL`), only for buildings nearer than that.
* `tools/media_check.py` fails on a building without its `.detail`. The steps for a new one:
  [modeling.md](../../modeling.md).

**The trial's flaws.** The castle's net: its picture now holds the whole diaper, every burnt header a brick of its own
with joints around it. Bricks in the door arches run in whole courses along the reveal. No dark strips at the ends of niche
bricks. Plaster has a fine grain, the plain brick bands the look of moulded brick. Logs are calmer in the shade, sawn
ends have a weak grain.

**Left without detail**, smooth by nature: window glass, water, gold, embers.

**Backs culled** (to pay for part of it). Buildings were drawn from both sides, every hidden back shaded as dearly as a front.
`detail_maps.py` now finds the triangles whose back can be seen (rays, the winding number, edges run the same way
twice); a mostly closed building is drawn without the others. More than 15 % seen (the Order's, the timber frame house, the wooden
church, the kremlin's tower, wall and church, ...): as before, from both sides. Twelve shots around each building, with
and without: single pixels on edges differ, and about 100 under the terem's roof.

**Left as they are.** The church's brick is about 4 % darker at 1 to 5 m than from afar (castle under 2 %, izba under
0.5 %): it comes evenly from 9 m on. Black gaps between the logs of `kremlin_church`'s apse and strips in some windows
were there before: holes in the meshes.

### Cost

AMD Radeon (renoir, integrated), 1920 x 1080, VSync off, offscreen, main at a5b6b16 against this, alternating, median of 5
rounds (the last four spots 4). GPU ms, then FPS.

| spot | Decor main | now | frame main | now | FPS main | now |
|---|---|---|---|---|---|---|
| Laumkiemis, between the houses | 3.86 | 3.88 | 9.83 | 9.85 | 107 | 105 |
| Kernavė, German street | 2.51 | 2.83 | 7.60 | 8.00 | 125 | 116 |
| Kernavė, the duke's yard | 3.47 | 4.21 | 7.25 | 8.17 | 127 | 118 |
| Medvėgalis, the fort | 2.94 | 3.24 | 6.60 | 7.00 | 136 | 132 |
| castle wall, 2 m | 1.34 | 2.57 | 4.38 | 5.62 | 220 | 171 |
| church, 2 m | 1.91 | 3.61 | 5.56 | 7.34 | 169 | 128 |
| izba, 2 m | 2.66 | 2.91 | 6.46 | 6.80 | 145 | 140 |
| village | 4.80 | 4.72 | 10.39 | 10.41 | 106 | 104 |
| forest | 4.04 | 3.63 | 9.73 | 9.25 | 119 | 119 |
| hills | 3.41 | 3.49 | 7.79 | 8.04 | 122 | 116 |
| dungeon | 0.00 | 0.00 | 3.88 | 3.99 | 192 | 192 |

Before the backs were culled the duke's yard stood at 101 FPS, Medvėgalis at 117. Tried and dropped, a few FPS at most: less
anisotropic filtering, a reach of 11 m.

Memory (worked out): the shared pictures 8 MB, the fieldstones' edges 16 MB for all 13, the vertices' detail 38 MB at the
very most, were every building on one map. In the repository: 11 MB of `.detail`, 7 MB of pictures, 3.5 MB of edges.
Load, start to first frame, median of 5: Kernavė 1.07 to 1.23 s, Pagirys 1.06 to 1.14 s.

## Play-test

* `bin/game --play tests/play/building-detail-textures.txt` (the church), `.castle.txt`, `.izba.txt`, `.village.txt` (thatch
  and shingles), `.town.txt` (plaster and timber): walk up until the wall stops you: brick, joints, shingles, straw and
  wood grain stay crisp, no seams, no pattern that repeats visibly.
* Walk back to 20 m: the look of before, no pop on the way.
* Walk round a house and look under its roof: no face missing.
