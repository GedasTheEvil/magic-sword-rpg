# Scenario command go: the party walks to a door, a person or a point by itself

Status: solved 2026-12-27. Was: draft 2026-12-27, size S, needs nothing first.

From the friction check of 2026-12-27.

## Problem

Writing a scenario is trial and error with metres: the party must stop within 2.5 m of a door, and `walk forward 11.5` is worked out by hand from the
map. The transcripts since 2026-12-22 show 581 edits of scenarios, 43 of 190 scenario jobs failed. Both scenarios written on 2026-12-27 failed first for this alone: 0.25 m too far
from the door, twice.

## Plan

* `go X Z`: the party walks there on the map's walk grid (`src/world/walk_grid.h`, the villagers' and monsters' way finding), turning as it must, and
  stops within 0.3 m. Fails when no way leads there or a time is over, and says where it stopped.
* `go door ID`, `go npc ID`, `go chest ID`: to a spot in reach of it, looking at it, so that `use` follows.
* Indoors the grid may not cover movers and ladders: `go` within one floor there, else an error that says to use `walk`.
* `walk` stays for what tests walking.

## Check

* Unit tests of the way's following; a scenario that goes to a door round a house, to a person who walks, and to a place walled in (it fails as said).
* docs/testing.md: the rows, and "prefer `go`".
