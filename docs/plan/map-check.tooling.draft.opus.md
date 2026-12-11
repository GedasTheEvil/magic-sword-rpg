# The map checker: reachability, links, volumes, lights

Status: draft 2026-12-11, size M, needs [first-person-movement](first-person-movement.feature.draft.opus.md), [map-movers](map-movers.feature.draft.opus.md) first.

## Problem

Every shipped map must be playable, as dungeon-crawl's campaign levels passed `levelcheck` with no warnings. The
rules are in [design.md](../design.md#maps).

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
