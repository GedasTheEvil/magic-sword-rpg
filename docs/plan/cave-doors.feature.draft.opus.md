# Cave entrance and exit models: a wooden door in the rock

Status: draft 2026-12-15, size M, needs nothing first.

## Idea

The bat cave's door (plan [bat-cave](solved/bat-cave.feature.md)) is a bare spot at the outcrop's rock face in Pagirys,
and its exit inside is a plain rock wall: nothing shows where to press F. The user (2026-12-15): models for the
entrance and the exit, at least a wooden door.

## Plan

* Outside: a decor model (Blender 5, procedural, docs/modeling.md), e.g. `cave_door`: a rough plank door in a timber
  frame set into the rock, sized for the party (about 1.2 x 2.2 m), maybe a few stones or a lintel log round it so it
  sits in the cliff. Its row in `content/tables/decor.tsv` with a collision box (the party stands in front of it, does
  not walk into the cliff through it). Placed in `content/maps/pagirys/region.map` at the outcrop's cliff foot, its
  door line (`door 59 119 map bat-cave entrance mouth yaw 90`) in front of it; move both together if the cliff face
  wants another spot. Check the terrain round it (tools/map/terrain.py if the slope buries the frame).
* Inside: the mouth's west wall (`exit mouth 5`) shows the same door from behind: either `wall mouth 5 tex door_wood`
  (the existing texture, quick) or the model placed as decor at the wall (yaw facing in), so in and out look alike.
  The daylight light stays beside it.
* Reusable: other cave or cellar doors later use the same model (a variant without the stones for a cellar: the
  implementer's choice).
* Open: a door that swings open as the party goes through (an animated clip) or a still one; still is enough.
* `bin/mapcheck` clean on both maps; the bat-cave unit test and the solved scenario's door still work.

## Play-test

* `bin/game --map pagirys --at 56 119`, looking east: a wooden door in the rock at the hill's foot; F enters.
* Inside, turn round at the mouth: the door shows on the west wall; F leads back out. 
