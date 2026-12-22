# Germanic and Slavic houses and a wooden church: models of the other peoples

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). Villages build as their people do
(design.md Buildings of the peoples): so far every model is Baltic. Kernavė's Germanic and Slavic districts need
their peoples' houses, and plans order-town and slavic-town reuse them. The post mill exists (`windmill_post`).

## Plan

* New decor models (Blender 5, docs/modeling.md; `tools/blender/models/village.py`'s way, `decor.tsv` rows with
  boxes and doors): a Germanic timber-framed house (dark beams, white infill, a steep roof), a Slavic log house
  (unlike the Baltic one: carved window frames and gable boards, a different roof), a wooden church (a Christian
  one: a small timber nave, a belfry or a cross on the gable).
* Each also as a `tools/map/sets/` set if a yard goes with it (as the farmstead), for decor.py place.
* design.md Buildings of the peoples: the new houses.

## Decided by the agent

* One model each: `timber_frame_house` (6.2 x 7.6 m, 10.3 m to the chimney's top; red clay tiles), `izba` (6.2 x 7.4 m, 7.3 m to the
  horse's head), `wooden_church` (15 m long, the cross 16.8 m up). Gables to the front, doors at X 0 of the first box.
* Yards: `germanic_yard`, `slavic_yard`; none for the church (it stands on a square).
* The izba's porch floor is 0.6 m up, climbed by a step; the shutters and carvings are painted (blue, white, red).
* Shown on the test region's street, west of the Baltic log house (its ground there flattened to 2.8 m).

## Play-test

`bin/game --play tests/play/peoples-houses.txt`

* You stand south of four buildings, from left to right: the wooden church, the Germanic timber-framed house, the
  Slavic izba, a Baltic log house. Each reads as its own people's at a glance.
* Walk round them: no holes, no flicker, nothing floating; walls stop you, the timber-framed house's upper storey
  passes over your head.
* Climb the izba's step and porch up to its door. (No door opens yet: plan kernave-districts.)
