# Cave entrance and exit models: a wooden door in the rock

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio low, needs nothing first.

## Idea

The bat cave's door (plan [bat-cave](bat-cave.feature.md)) is a bare spot at the outcrop's rock face in Pagirys,
and its exit inside is a plain rock wall: nothing shows where to press F. The user (2026-12-15): models for the
entrance and the exit, at least a wooden door.

## Plan

* Outside: a decor model (Blender 5, procedural, docs/modeling.md), e.g. `cave_door`: a rough plank door in a timber
  frame set into the rock, sized for the party (about 1.2 x 2.2 m), maybe a few stones or a lintel log round it so it
  sits in the cliff. Its row in `content/tables/decor.tsv` with a collision box (the party stands in front of it, does
  not walk into the cliff through it). Placed in `content/maps/regions/pagirys/region.map` at the outcrop's cliff foot, its
  door line (`door 59 119 map bat-cave entrance mouth yaw 90`) in front of it; move both together if the cliff face
  wants another spot. Check the terrain round it (tools/map/terrain.py if the slope buries the frame).
* Inside: the mouth's west wall (`exit mouth 5`) shows the same door from behind: either `wall mouth 5 tex door_wood`
  (the existing texture, quick) or the model placed as decor at the wall (yaw facing in), so in and out look alike.
  The daylight light stays beside it.
* Reusable: other cave or cellar doors later use the same model (a variant without the stones for a cellar: the
  implementer's choice).
* A still model, no opening clip (the user, 2026-12-15).
* `bin/mapcheck` clean on both maps; the bat-cave unit test and the solved scenario's door still work.

## As built

* `cave_door` and `cellar_door` in `tools/blender/models/village.py`: one plank leaf (1.2 x 2.1 m, strap hinges, a
  ring) in a frame of round logs. The cave door sits in angular boulders with a body of rock behind it; the cellar door
  is the same door for a flat wall, its hinges on the other side (the cave door seen from behind).
* Outside at 58, 119, the `door` line moved there from 59, 119 (the leaf's face): the foot of the outcrop, where the
  ground is still level. The slope behind raised by up to 0.9 m and painted rock round the frame (terrain.py, in
  place), so the hill holds the boulders.
* Inside the model, not the `door_wood` texture, on the mouth's west wall. The daylight light is unchanged, at night
  too (as before: an indoor map's lights do not follow the clock).
* Scenarios: `tests/scenarios/solved/cave-doors.txt`, `cave-doors-night.txt` (F both ways, a shot from each side).

## Play-test

`bin/game --play tests/play/cave-doors.txt` (in front of the outcrop, looking east)

* A wooden door in the rock at the hill's foot; F enters.
* Inside, turn round at the mouth: the door shows on the west wall; F leads back out. 
