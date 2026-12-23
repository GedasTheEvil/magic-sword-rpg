# The Order's red-brick castle: the first stone castle model set

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Split from [order-town](../order-town.feature.draft.opus.md) (2026-12-20): Ritterburg's castle, the first stone castle in the game.

## Plan

* A red-brick castle as a model set (Blender 5, docs/modeling.md; decor rows with boxes and doors): wall pieces,
  corner towers, a gate house, the keep or convent house with the commander's hall's door. Pieces placed by
  `tools/map/decor.py` (a set in `tools/map/sets/`), so later Order castles reuse them.

## Done

* Models (`tools/blender/models/order_castle.py`): `order_wall` (8 m) and `order_wall_short` (4 m), a battlement on corbels
  over a wall walk; `order_tower` (19 m to its spike, a door into the yard); `order_gate` (a pointed passage 3.4 m wide,
  the leaves open, the portcullis up, the Order's mark over it); `order_convent` (20 x 10 m, stepped gables, four
  turrets, the commander's hall's door in its porch). Fieldstone foot 0.6 m into the ground, real brick courses whose net of burnt bricks
  runs on from piece to piece. decor.tsv rows with boxes; the files in the `buildings` group.
* The set `tools/map/sets/order_castle.tsv`: 36.6 m square, for flat ground 46 m across. A castle of another size: how
  the pieces join is in the script's docstring.
* The hall's door has no `door` line yet: the building screen is plan order-commander's, the place order-town's. It
  goes 0.8 m north of the set's middle at turn 0.
* The test map `content/maps/test/test-castle/` holds the set; scenarios `order-castle` (from the road), `-corner`, `-gate`, `-yard`,
  `-back` (shots), `-walk` (through the passage), `-door` (onto the step). `bin/mapcheck` clean.

## Play-test

`bin/game --play tests/play/order-castle.txt`

* From the road: a red-brick castle, its walls, four corner towers and the gate house with the Order's shield.
* Round it: no gaps where walls meet each other, a tower or the gate.
* Through the gate: the way is free, the yard, the convent house facing the gate, up to its door (it does not open yet).
