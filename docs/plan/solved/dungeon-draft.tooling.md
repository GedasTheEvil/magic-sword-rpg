# A dungeon drafting tool: rooms and passages to an indoor.map

Status: solved 2026-12-27. Was: draft 2026-12-26, size M, needs nothing first.

## Problem

The user, 2026-12-26 (from the state of the game: dungeons are its biggest content gap). `tools/map/region_gen.py` drafts
outdoor regions; an `indoor.map` is written by hand, vertex by vertex. Shared edges must match point for point, polygons
wind clockwise, doors and exits count edges by number. At least four dungeons are to come (three proofs of plan
[sorcerer-proofs](../sorcerer-proofs.feature.draft.opus.md), Vilkakalnis).

## Plan

* `tools/map/dungeon_gen.py NAME PLAN`: from a short text of rooms (id, centre, size, floor, ceiling, shape: hall, cave,
  round) and links (passage, slope, stairs, door, secret door, crawl; from, to, width) it writes the sectors, their shared edges, the
  `door`, `mover` and `exit` lines with the right edge numbers, one light a room and the entrance.
* The author places the rooms, not a random generator: the tool does the geometry, the design stays a person's or an agent's.
  A `--seed` only roughens cave walls.
* Run once a dungeon, as `region_gen.py`: it refuses to write over a map; from then on `indoor.map` is the source.
* Monsters, chests, traps and decor stay the author's, as comments with a place a room.
* Syntax of the file: [design.md](../../design.md#maps), Indoor details, Mover details. Look with `python3 tools/map/render.py`.
* Tests beside the tool, as `region_gen_test.py`: each room shape and link kind; the written map passes `bin/mapcheck`.
* Docs: development.md or design.md (Maps, Tools), where-is-x.md, AGENTS.md (Maps) one line.

## Fixed when

A plan of about eight rooms with every link kind gives a map with no error and no warning from `bin/mapcheck`, walked through in a
scenario from the entrance to the last room.
