# Indoor maps: sectors, rooms over rooms, textures, lights, decor

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size L, needs [map-outdoor](map-outdoor.feature.md) first.

## Idea

The second map kind, as decided in [design.md](../../design.md#maps): sectors with floor and ceiling heights, overlapping in plan view when their
height ranges do not.

## Plan

* In `src/world/`: `sector ID poly X,Z ... floor H ceil H [floor-slope ...] tex floor=... ceil=... wall=...`,
  `wall SECTOR EDGE tex ... [scale S] [offset U V]`, `light X Y Z radius R colour R G B [flicker]`, `ambient L`,
  `model`, `entrance ID X Y Z yaw`. Two sectors join through edges that share both end points, where their heights
  meet; the wall pieces above and below the opening are built.
* Load-time errors: a polygon that self-intersects or is wound wrong, intersecting sector volumes.
* The mesh built at load: floors, ceilings, walls, texture coordinates in world metres (2 x 2 m default), normal maps.
* Lights into `Lighting` (16 nearest); decor models with a collision box (plan [object-collision](../object-collision.feature.draft.opus.md)).
* The texture table: name, PNG, normal map, surface kind (footsteps).
* The top-down render for indoor maps: sectors by floor height, walls, entrances, a height filter (`--from --to`).
* A test dungeon `content/maps/test-dungeon/`: rooms, a corridor, stairs (a row of sectors), a ramp, a gallery over a
  hall, torches.
* Unit tests: the parser, polygon checks, the join of two sectors, the volume overlap check.

Decisions taken while building it (written into [design.md](../../design.md#maps), Indoor details): placed models
use `decor ID X Y Z [yaw DEG]` (as regions' `decor`, with the base height); textures a sector does not name come from a
`textures FLOOR CEIL WALL` line; slopes are `DX,DZ`, the rise a metre east and south of the polygon's first point. An
edge may join several sectors one above the other. Decor carries its flame (decor.tsv `fire`, `fire_at`): drawn with
dungeon-crawl's fire particles and lit with its light, so a torch needs no `light` line. The stone textures come from
dungeon-crawl's `surfaces.py` (copied as `tools/textures/surfaces.py`), the torch and brazier from its `decor_torch`
and `decor_brazier` (at 2.5 m a tile).

## Play-test

* `bin/game --map content/maps/test-dungeon`: from the entry room walk north through the corridor into the hall, then
  east into the stairwell and up the steps to the gallery; look down into the hall (right mouse button).
* Back in the entry room, west down the ramp into the crypt: the view sinks with the ramp; walls stop you.
* The torches and the hall's brazier burn (flame, smoke, flickering light); the stone has relief in their light.
* `python3 tools/map/render.py content/maps/test-dungeon` then `tmp/map-test-dungeon.png`: the rooms by floor height.

## Play-test feedback

### Round 1 (2026-12-11)

- [x] the torches have no fire, make them like dungeon-crawl's torches: its fire particles ported (render/fire.*), decor.tsv's `fire` and `fire_at` give a model its flame and light; the torch and a brazier at 2.5 m a tile
