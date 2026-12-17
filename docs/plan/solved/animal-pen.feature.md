# A fenced field with farm animals

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-17, size S, needs [village-animals](village-animals.feature.md) first.

## Idea

A fenced pasture by Laumkiemis (`content/maps/regions/pagirys/`) with the farm animals of
[village-animals](village-animals.feature.md) inside it: cows and goats grazing behind a fence, the way a
farm village keeps them. Part of the village props list ([village-props](../village-props.feature.draft.opus.md)).

## Plan

* A field of about 20 x 15 m on flat ground next to the barn or the fields, ringed with the existing `fence` decor
  (as the yard fences in `region.map`), with a gap or a gate on the village side. Flatten the ground there first with
  `tools/map/terrain.py` if needed; never regenerate the region.
* Its fence posts carry the `fence` collision box, so the animals stay in; a closed gate (the `palisade_gate` style
  or a fence-rail gate) or no gap at all is the implementer's choice, as long as the animals cannot walk out.
* Put cows and goats (two to four of each) in it, their home area the field, the way village-animals places them.
  Chickens and dogs stay in the yards.
* `bin/mapcheck` clean; a unit test or scenario that an animal at the field's edge does not leave it.

## Done (2026-12-17)

* `content/maps/regions/pagirys/region.map`: a 20 x 14 m pen at x 170 to 190, z 244 to 258 on the barns' flat (no
  terrain edit needed: under 0.4 m of rise in its north-west corner), 33 `fence` pieces round it, a 2 m gate gap in
  the east side towards the village (no gate model: a closed pen would leave the animals out of the party's reach,
  `bin/mapcheck`). The fence is 1.05 m high: the party can jump it, the animals cannot.
* Three cows and two goats inside (moved from the meadow and the south of the barns), `wander 3.5` from spots within
  3 m of the middle: their wander goals stay inside; a fleeing one may run out of the gap and comes home after.
* `tests/unit/monsters_test.cpp`: a cow 2.5 m off a pen's fence wanders 300 s and never leaves it.

## Play-test

* `bin/game --play tests/play/animal-pen.txt`: at the pen's gate gap north of the barns, looking in.
* Cows and goats graze and wander inside the fence and do not leave it.
* Walk along the fence: the party cannot walk through it (the gap lets it in).
