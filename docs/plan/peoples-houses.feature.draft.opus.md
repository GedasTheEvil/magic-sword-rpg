# Germanic and Slavic houses and a wooden church: models of the other peoples

Status: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). Villages build as their people do
(design.md Buildings of the peoples): so far every model is Baltic. Kernavė's Germanic and Slavic districts need
their peoples' houses, and plans order-town and slavic-town reuse them. The post mill exists (`windmill_post`).

## Plan

* New decor models (Blender 5, docs/modeling.md; `tools/blender/models/village.py`'s way, `decor.tsv` rows with
  boxes and doors): a Germanic timber-framed house (dark beams, white infill, a steep roof), a Slavic log house
  (unlike the Baltic one: carved window frames and gable boards, a different roof), a wooden church (a Christian
  one: a small timber nave, a belfry or a cross on the gable).
* Each also as a `tools/map/sets/` set if a yard goes with it (as the farmstead), for decor.py place.
* design.md Buildings of the peoples: the new houses.

## Play-test

* `bin/model-viewer` on each (or a scenario shot of them side by side with a Baltic log house): three peoples'
  houses that read apart at a glance.
