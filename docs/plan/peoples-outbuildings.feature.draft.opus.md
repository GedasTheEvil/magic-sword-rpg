# Stables, barns and storehouses of the Germanic and Slavic towns, a second house shape

Status: draft 2026-12-24, size M, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: design.md already says each people builds its own way; the looks are the implementer's, as before.
Coordinates are X Z in metres.

## Idea

`stable`, `barn` and `granary` in `village.py` are Baltic: grey logs, thatch, crossed horse heads. They stand in every
town. In Ritterburg the thatched log stable is the first house inside the south gate (298.6,294.4), and the Order's
tithe barn (324,206.5) and granary (342,207) are a Balt's. In Belozersk the stable (197,264) and all 12 granaries are.
Ritterburg's 30 houses are one shape in three colours; Belozersk's 28 izbas are one house in one colour.

## Plan

Models in `tools/blender/models/village.py`, each with its normal map and `.detail`, a `decor.tsv` row, shown on
`content/maps/test/test-buildings/`:

* `stable_germanic`: a timber frame under red tiles, a wide open bay to the street with two stalls and hay in it.
* `barn_germanic`: the Order's tithe barn: a brick foot, timber frame, a high tiled roof, one big double door (Konrad:
  "grain in the barn before winter").
* `storehouse_germanic`: a small brick store with a stepped gable, a hoist beam over its loft door.
* `stable_slavic` and `ambar`: honey logs, board roofs, carved white gable boards; the ambar raised on posts, a small gallery.
* `stable` (Baltic) gets one leaf of its door open on straw and a dark stall: today it is a shut house with a hay rack.
* **A second house shape each**: `timber_frame_cottage` (one storey, the eaves to the street, for the craftsmen's lane)
  and `merchant_house` (three storeys, narrow, a hoist in the gable, for the square); the izba's shutters and gable
  fields in two more colours by `tools/textures/house_colours.py`'s way, and a longer izba with a covered yard gate.
* The front wall and the door stay where the old models have them, so a town swaps an id and keeps its `door` line.
* Sets in `tools/map/sets/`: `slavic_yard_granary` takes the ambar.

The towns take them in their own drafts ([ritterburg-quarters](ritterburg-quarters.feature.draft.opus.md),
[belozersk-town-life](belozersk-town-life.feature.draft.opus.md)): this plan edits no region map.

## Play-test

* The test map: the new buildings beside the timber-framed house, the izba and the Baltic stable: which people built
  each is clear at a glance.
* Walk round each and up to its door: no black faces, no gaps, the open bays can be looked into.
