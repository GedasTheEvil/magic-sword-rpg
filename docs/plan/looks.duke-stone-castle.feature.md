# The duke's castle in stone and brick: the grandest seat in the land

Status: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2027-01-01, size L, needs nothing first.

## Idea

The user, 2027-01-01: the duke's castle is of stone and brick; the wooden palisade remains. The duke has the highest rank in the game, and
his castle should show it. Today it is a timber castle (plan [duke-castle](solved/duke-castle.feature.md)), plainer than the
Order's brick one (plan [order-castle](solved/order-castle.feature.md)). This replaces the decision of 2026-12-20, "not huge, smaller than the Order's".

## Decided (the user)

* The castle's buildings are of stone and brick.
* The wooden palisade stays: the castle's own ring on the hilltop is a wooden fence as now, never a brick wall. The town's palisade stays too.
* The ring may grow a bit (14 m radius now).
* The keep is taller than every church tower and kremlin tower in the game.
* It looks like the seat of the highest rank: above the bajoras' fort, the boyar's kremlin and the commander's castle.

## Plan (the agent's, open to change)

* **The palisade**: the ring of `palisade` pieces runs between stone towers and a stone gate.
* **Grand by height and finish, not by area**: the duke's hill has a flat top of about 22 m radius, the ring is 14 m. The Order's set needs 46 m of flat ground
  and does not fit. So the hall becomes a tall keep, its top above the Order's towers (19 m), on a hill of 26 m: the landmark of the town. The ring
  grows to about 16 to 17 m if the keep needs the room, all of it on the flat top; `terrain.py` only for small repairs.
* **Its own look, not the Order's**: a high fieldstone base, red brick above it with white plastered bands and blind arches, glazed tiles in yellow and red on the
  roofs (the duke's colours), his sign (`tools/textures/duke_sign.py`, the gate with the sun wheel) large over the gate and the hall's door, his banners on the towers. Baltic with a Roman touch
  (round arches), as the sign; no pointed arches, no Order's mark.
* **Models**, a new script beside `order_castle.py`, sharing its brick and fieldstone helpers:
  * `duke_gate`: the gate house over the ramp, its passage at least as wide as `castle_gate`'s, the leaves open.
  * `duke_tower`: the three corner towers, the palisade's ends running into their walls without a gap.
  * `duke_hall`: same id, a new model: keep and hall in one, its door where the `door` line has it (or move the line), lit windows at night (`late`).
  * The steward's house (`log_house_small` now) of stone and brick too; the granary may stay of wood.
* **Medvėgalis keeps `castle_gate` and `castle_tower`**: its fort stands on the same timber models, so those are not changed. Timber for a bajoras, stone for a duke.
* **Map**: `tools/map/sets/duke_castle.tsv` with the new ids, the same lines in `content/maps/regions/kernave/region.map` (centre 218,220, turn 45). The ramp's top, the
  Leitis' places and paths, and the way from the ramp's foot to the hall's door stay free (test of plan [kernave-castle-ramp](solved/kernave-castle-ramp.bug.md)).
* **Inside**: the hall's picture `hall_duke` (`interior_halls.py`, oak logs now) gets stone walls, brick arches, a painted beam ceiling, hangings with the sign; the high seat, the
  hounds and the fire stay. The richest of the four lords' halls.
* **Texts**: Daugirdas' topic "The castle" (`content/talk/kernave/daugirdas.txt`: "oak logs", "Not as big as the Order's brick castles"). New: the fathers built it of oak,
  the duke built it again in stone and brick, and kept the palisade. Grep the other talk files for the castle too: a Leitis' line ("The Order builds in brick. Brick does not hold a hill. Men do.") and Skirmantas' "Medvėgalis" ("The Order builds in brick because it
  is afraid") would mock the duke's own castle, and Skirmantas is his vassal. If the duke has left by then (plan [duke-leaves](events.duke-leaves.feature.draft.opus.md)), he built it before he went, and his seat in the hall's picture is empty.
* **Docs**: glossary (duke's castle, duke's hall), where-is-x.md, modeling.md, design/setting.md (Buildings of the peoples).
* **Tests**: `talk_test.cpp` counts `castle_gate` and `castle_tower` in Kernavė; `gate_ground_test.cpp` gets `duke_gate`. The scenarios `duke-castle*`, `kernave-duke*` and
  `kernave-castle-ramp` pass; `bin/mapcheck` clean.

## Done

* Models (`tools/blender/models/duke_castle.py`): `duke_gate` (8 x 5.4 m, a round-arched way 3.4 m wide), `duke_tower` (round, 17 m), `duke_hall` (the keep, 9 m
  square and 28 m high, a wing 8.3 m to the eaves on each side), `duke_house` (the guards' house). The highest before was the Order's church, 20 m.
* The ring: towers 16 m from the middle (14 before), the gate where it was; the hill's ground is untouched. The palisade's ends stand inside the walls.
* The hall's door is where it was. The guards moved a step out with the gate; Vilgaudas walks round the east tower, Jaugaila in the yard.
* The granary stays of wood. `hall_duke` is painted anew: field stones, brick, white pillars, round arches, a painted ceiling, the duke's sign (not the crossed spears).
* Texts: Daugirdas' "The castle", a Leitis' line, Skirmantas' "Medvėgalis". The duke is still there (plan duke-leaves comes later).
* Tests: `tests/unit/duke_stone_castle_test.cpp` (the keep the tallest, no gap in the ring), `talk_test`, `gate_ground_test`; scenario `duke-stone-castle`.

## Play-test

`bin/game --play tests/play/duke-stone-castle.txt`, the timber fort: `bin/game --play tests/play/duke-stone-castle.fort.txt`

* From the market square and from the east road: does the castle rule the town, and is it unlike the Order's?
* Up the ramp, through the gate, round the yard: no gaps where the palisade meets stone, the way is free.
* Into the hall: does it look like the highest lord's? Then Medvėgalis: its timber fort is as before.
