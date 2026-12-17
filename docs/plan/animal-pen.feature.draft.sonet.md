# A fenced field with farm animals

Status: draft 2026-12-17, size S, needs [village-animals](village-animals.feature.draft.opus.md) first.

## Idea

A fenced pasture by Laumkiemis (`content/maps/regions/pagirys/`) with the farm animals of
[village-animals](village-animals.feature.draft.opus.md) inside it: cows and goats grazing behind a fence, the way a
farm village keeps them. Part of the village props list ([village-props](village-props.feature.draft.opus.md)).

## Plan

* A field of about 20 x 15 m on flat ground next to the barn or the fields, ringed with the existing `fence` decor
  (as the yard fences in `region.map`), with a gap or a gate on the village side. Flatten the ground there first with
  `tools/map/terrain.py` if needed; never regenerate the region.
* Its fence posts carry the `fence` collision box, so the animals stay in; a closed gate (the `palisade_gate` style
  or a fence-rail gate) or no gap at all is the implementer's choice, as long as the animals cannot walk out.
* Put cows and goats (two to four of each) in it, their home area the field, the way village-animals places them.
  Chickens and dogs stay in the yards.
* `bin/mapcheck` clean; a unit test or scenario that an animal at the field's edge does not leave it.

## Play-test

* `bin/game --play tests/play/animal-pen.txt`: start at the fence, facing the field.
* Cows and goats graze and wander inside the fence and never leave it.
* The party cannot walk through the fence.
