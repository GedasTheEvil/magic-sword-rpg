# The map checker: reachability, links, volumes, lights

Status: solved 2026-12-11. Was: draft 2026-12-11, size M, needs [first-person-movement](first-person-movement.feature.md), [map-movers](../map-movers.feature.md) first.

## Problem

Every shipped map must be playable, as dungeon-crawl's campaign levels passed `levelcheck` with no warnings. The
rules are in [design.md](../../design.md#maps).

## Plan

* `bin/mapcheck content/maps/*` on the `world` library and the movement's collision (the same tuning header: radius
  0.4, height 1.8, step 0.5, slope 40 degrees, jump 1 m up and 3 m across, fall damage from 6 m).
* Reachability from the start and every entrance over walkable ground, steps, slopes, jumps (reported) and drops (an
  error unless there is a way back or an `intended` mark).
* Errors: an unreachable door, entrance, spawn or treasure; a link without its way back; an arrival on unwalkable
  ground; intersecting volumes; a key behind its own door (movers open once their trigger is reachable). Warnings:
  more than 16 lights reach one place.
* `make check` runs it on `content/maps/`; AGENTS.md gets the rule: no warnings on any shipped map.
* Tests on small broken maps in `tests/maps/`.

## Choices (the implementer's, 2026-12-11)

* The checker is `src/world/map_check.*` (GL-free, `checkMap` over a `CheckedMap`), `bin/mapcheck [-v] MAPDIR...`
  (`tools/mapcheck/`) loads the maps, the decor's boxes (the row's, else the model's frame 0, as the game) and the
  lights (`light` lines, decor flames through `render/flame_light.h`, `Lighting::MAX_LIGHTS`: constants only, no GL
  linked). The flames (`Flame`, `flameOf`) moved from the game to `world/flames.*`, `lightOf` to `render/flame_light.h`,
  `moverFaces` out of `MapMovers` (movers.h): the game and the checker share them.
* Reachability moves the body with `moveBody` itself, a grid's step eight ways from every place (indoors 0.5 m,
  outdoors 2 m), a jump where a walk is stopped or drops; places are grid cell, sector, floor height and on-a-box.
  Monsters block no way (they move). Both shipped regions take about a second each.
* Movers: start at FROM; free once their trigger is reached (a `use` face or standing in it, a `step` on the floor, a
  switch naming it). A free door stands at its higher ceiling; free lifts are tried at both ends in every combination
  (up to 6), the party riding between them. Keys count as carried: no map places items, so the key-behind-its-door
  and treasure checks wait for the plan that places items.
* "Unreachable entrance": each entrance's arrival needs walkable ground within 2 m and a way out. A trap (a place with
  no way back to a way out: an exit, a map door, an edge with a neighbour, the start) is one error per area at the
  one-way move into it. No `intended` mark: no shipped map needs one; it comes with the first drop meant one-way.
* Edges with a neighbour: arrivals tried every 8 m along them. Monster spawns: in reach within 3 m.
* Notes (`-v` only): places reached, places only a jump reaches, sectors never stood in. Errors and warnings fail.
* Tests: `tests/unit/map_check_test.cpp` on the broken maps in `tests/maps/` and small maps and regions in the test.
* Shipped maps: no fixes needed. The check found a movement bug instead (the party walks and jumps through a wall
  between sectors that do not join): [movement-unjoined-walls](../movement-unjoined-walls.bug.draft.opus.md).
