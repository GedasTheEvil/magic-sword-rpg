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

## The trial (2026-12-23, branch `building-detail-textures`, not merged)

The user widened it the same day: "we have the main texture and some tiles for detail"; "tests with different approaches
from far away, some normal distance, and nearby to see how it renders". So three ways in one build, F7 steps through
them (the screen names the one now on; a scenario: `key F7`):

* **0**, as before: the baked picture and its normal map.
* **A**, grain: the baked picture times a tiling grain, with its relief (pores, wood grain, chipped brick faces).
* **B**, mix: brick, fieldstone, roof tiles and boards have sharp joints of their own, lined up with the baked ones; the
  baked picture gives each brick its colour, dirt and shade. Everything else as A. The game starts with B.

All three are the same from 14 m on; the detail comes in between 14 and 6 m.

### How it works

* `tools/blender/detail_maps.py` writes `<name>.detail` beside the `.md3`: per triangle corner the layer (wood, plank,
  brick, header brick, fieldstone, roof tile, plaster, rock, painted wood) and the place on its picture, from the same
  pattern coordinates the baked courses came from. That is why the joints agree. No mesh and no colour picture changed.
* Six pictures of 512 px with normal maps (`tools/textures/details.py`), 320 to 640 px per metre (the ground: 128).
* **B without ghosts of the blurry joints.** Each brick, tile and board takes the baked colour at the middle of its cell, where no
  joint reaches; the mortar takes its material's colour, darkened with a low mip level (3) of the baked picture. Where
  the middle lies behind a pillar (baked nearly black) the same course straight above is read. No more memory, up to
  three more texture reads. The other ways: a low mip level alone is free, but smears the burnt
  bricks and dirt into their neighbours; a separately baked shading picture is clean, but takes a bake and about 0.7 MB
  (1024 px, BC4) more per building, and was not needed.
* Fieldstones have no regular cell: `<name>_e.png` holds their distance to the joint, which stays sharp when stretched.
* The shader part is a program of its own (`DETAIL`), drawn only for buildings with a map nearer than 14 m.

### Per material

| material | 0 | A | B | recommended |
|---|---|---|---|---|
| brick, castle and church | blurred, the church's badly | crisp grain, the joints still blurred | crisp, joints and mortar too | B |
| fieldstone | blurred | grain only, the joints blurred | crisp, clear joints | B |
| roof tile | blurred | crisp face, soft gaps | crisp | B |
| boards (door, roof) | blurred | crisp grain | the same, and sharp seams | B |
| logs | blurred | crisp grain, a little streaky in the shade | the same as A | A |
| painted wood | flat | faint grain, crisp | the same as A | A |
| plaster, plain brick bands | flat | fine grain, weak: still rather flat | the same as A | A |

So: the build's mode B, which already is A for logs, paint and plaster. Logs in B: their joints are the mesh itself, so
there is nothing painted to replace. Against the ground beside the wall, brick, stone and tile in B are as sharp or
sharper; plaster and the plain bands are not.

The cross-fade, sixteen steps from 20 m to 1 m, the mean brightness of the wall's middle in B against 0: castle within 1 %,
izba within 0.5 %, the church's brick up to 6 % darker (from 9 m in, evenly: no step). No pop in the series.

### Cost

AMD Radeon (renoir, integrated), 1920 x 1080, VSync off, offscreen, builds and ways alternating, median of 5 rounds.
GPU ms of the pass Decor, then FPS. "main" is the build without this plan.

| spot | main | 0 | A | B |
|---|---|---|---|---|
| castle wall, 2 m | 1.40, 211 | 1.37, 211 | 1.96, 185 | 2.46, 168 |
| castle wall, 10 m | 1.31, 236 | 1.28, 234 | 1.45, 231 | 1.54, 226 |
| church, 2 m | 1.98, 165 | 1.98, 165 | 2.98, 139 | 3.68, 127 |
| church, 10 m | 0.87, 209 | 0.89, 208 | 1.02, 200 | 1.17, 197 |
| izba, 2 m | 2.69, 142 | 2.76, 141 | 3.98, 119 | 4.03, 119 |
| izba, 10 m | 1.28, 186 | 1.30, 186 | 1.60, 175 | 1.62, 176 |

So before a wall A costs 0.6 to 1.3 ms, B 1.1 to 1.7 ms; at 10 m up to 0.35 ms. The usual spots (3 rounds, main and B,
FPS): village 98 and 99, forest 109 and 109, hills 111 and 113, dungeon 182 and 186: no difference beyond the noise. Those
spots have none of the three buildings near.

Memory (calculated, not measured): the shared pictures 10.5 MB once; the edges 0.7 MB (1024 px) or 2.8 MB (2048 px) a
building with fieldstones; 28 bytes a vertex. A costs the same memory but for the edges. Load, median of 5: Kernavė 1.07 to 1.14 s, Pagirys 1.07 to
1.06 s.

Unchanged to the pixel (main's build against this one): village, forest, Kernavė, night, dungeon, bog cave, kremlin, the
paper doll; and way 0 at the three buildings.

### What the others need

* Run `detail_maps.py` with their script: 2 to 5 s a building, the edges included. No new export, no change of mesh or picture.
* New pictures and a `detail()` call for: shingle (roofs, walls, the kremlin's aspen), thatch and hay, turf, the kremlin's
  slanted boards. Without them those faces stay as now.
* A look at each on test-buildings, as with the normal maps.

### Left out, known flaws

* The castle's burnt headers are half dark, half red bricks without a joint between them: so they are in the baked
  picture too.
* In the shade of the castle's niche some bricks have a faint darker strip at one end. The church's curved door frame
  has thin squeezed bricks on its inner side.
* The shared pictures load with the first map that has such a building, not while walking.
* No option in the menu; F7 is a debug key.

## Play-test

* `bin/game --play tests/play/building-detail-textures.txt` (the church), `.castle.txt`, `.izba.txt`: walk up until the
  wall stops you, F7 to compare 0, A and B on the spot: the surface stays crisp, no seams, no pattern that repeats visibly.
* Walk back to 20 m: the look of before, no pop on the way.
* Say per material which way you like: brick, fieldstone, roof tiles, boards, logs, paint.
