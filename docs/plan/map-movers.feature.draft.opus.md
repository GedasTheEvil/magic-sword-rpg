# Moving doors and lifts, switches and keys

Status: draft 2026-12-11, size M, needs [map-links](map-links.feature.draft.opus.md) first.

## Idea

Moving parts in indoor maps, as decided in [design.md](../design.md#maps): a mover moves a sector's floor or ceiling between two heights.

## Plan

* `mover SECTOR floor|ceil FROM TO speed S trigger use|step|switch [key ITEM] [stay|return SECONDS]`,
  `switch SECTOR wall EDGE moves SECTOR...`.
* Doors (ceiling up), lifts (floor up and down), secret walls (a door with the wall's texture). The party rides a lift,
  a closing door stops at the party instead of crushing it.
* A key item opens its door; without it, a message.
* Movers in the save state once saves exist (the old-saves rule).
* Unit tests: mover motion, the triggers, the key.
* Traps and finding secrets (a perception skill): their own plans.

## Play-test

* `bin/game --map content/maps/test-dungeon`: open a door, take the lift up, find the key and open the locked door.
