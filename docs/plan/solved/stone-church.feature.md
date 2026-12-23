# A stone church model for the Order's lands

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size S, needs nothing first.

## Idea

Split from [order-town](../order-town.feature.draft.opus.md) (2026-12-20): Ritterburg's church is of stone (Kernavė's is wooden, plan
peoples-houses).

## Plan

* A stone (brick) Gothic church model (Blender 5, docs/modeling.md): a nave, a tower, pointed windows; a decor row with
  box and door.

## Decided by the agent

* `stone_church` (`tools/blender/models/order_church.py`): North German brick Gothic, 22 m long, the cross 20 m up. A
  massive west tower with a saddle roof between stepped gables, whitewashed blind niches, sound holes; a buttressed nave
  with tall pointed windows; a lower chancel. The Order's shield, a black cross on white, over the door.
* The door at X 0 on the front of the first box (11.4 m before the middle). It opens nothing yet: plan order-town.
* A 2048 texture (the other buildings: 1024): on walls this long a brick would be under two texels high.
* Shown on the test region's street, west of the wooden church (the ground there flattened to 3.4 m).

## Play-test

`bin/game --play tests/play/stone-church.txt`

* You stand before two churches: left the Order's of red brick, right the wooden one as in Kernavė. Each reads as its
  own people's at a glance.
* Walk round the brick one: no holes, no flicker, nothing floating; the walls and buttresses stop you.
* Up close: the door under its stepped arches, the shield with the black cross, the brick courses.
