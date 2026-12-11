# Indoor maps: sectors, rooms over rooms, textures, lights, decor

Status: draft 2026-12-11, size L, needs [map-outdoor](solved/map-outdoor.feature.md) first.

## Idea

The second map kind, as decided in [design.md](../design.md#maps): sectors with floor and ceiling heights, overlapping in plan view when their
height ranges do not.

## Plan

* In `src/world/`: `sector ID poly X,Z ... floor H ceil H [floor-slope ...] tex floor=... ceil=... wall=...`,
  `wall SECTOR EDGE tex ... [scale S] [offset U V]`, `light X Y Z radius R colour R G B [flicker]`, `ambient L`,
  `model`, `entrance ID X Y Z yaw`. Two sectors join through edges that share both end points, where their heights
  meet; the wall pieces above and below the opening are built.
* Load-time errors: a polygon that self-intersects or is wound wrong, intersecting sector volumes.
* The mesh built at load: floors, ceilings, walls, texture coordinates in world metres (2 x 2 m default), normal maps.
* Lights into `Lighting` (16 nearest); decor models with a collision box (plan [object-collision](object-collision.feature.draft.opus.md)).
* The texture table: name, PNG, normal map, surface kind (footsteps).
* The top-down render for indoor maps: sectors by floor height, walls, entrances, a height filter (`--from --to`).
* A test dungeon `content/maps/test-dungeon/`: rooms, a corridor, stairs (a row of sectors), a ramp, a gallery over a
  hall, torches.
* Unit tests: the parser, polygon checks, the join of two sectors, the volume overlap check.

## Play-test

* `bin/game --map content/maps/test-dungeon`: walk through the rooms, up the stairs to the gallery and look down into
  the hall; the stone has relief in the torchlight.
