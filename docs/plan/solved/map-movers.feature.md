# Moving doors and lifts, switches and keys

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [map-links](map-links.feature.md) first.

## Idea

Moving parts in indoor maps, as decided in [design.md](../../design.md#maps): a mover moves a sector's floor or ceiling between two heights.

## Plan

* `mover SECTOR floor|ceil FROM TO speed S trigger use|step|switch [key ITEM] [stay|return SECONDS]`,
  `switch SECTOR wall EDGE moves SECTOR...`.
* Doors (ceiling up), lifts (floor up and down), secret walls (a door with the wall's texture). The party rides a lift,
  a closing door stops at the party instead of crushing it.
* A key item opens its door; without it, a message.
* Movers in the save state once saves exist (the old-saves rule).
* Unit tests: mover motion, the triggers, the key.
* Traps and finding secrets (a perception skill): their own plans.

## Choices (the implementer's, 2026-12-11)

* A trigger toggles: at FROM (or on the way back) it sends the mover to TO, else back. `stay` is the default;
  `return S` also brings it back after S seconds at TO. The sector line is the shape the checks read (a door written
  open); the mover starts at FROM; both ends are checked (floor not over ceiling, no volume intersecting).
* `use`: the use key at one of the mover's faces (the walls of the sectors it joins, used as a map-links door: 2.5 m,
  60 degrees, from their side), or standing in it. A link door in reach goes first. `step`: the party entering its
  floor's sector. `switch`: only switches move it; a switch moves any mover it names (and checks their keys).
* Squeezing: a ceiling coming down on the party, or a floor lifting it into its ceiling, turns back (Doom's door);
  a riding party's feet follow the floor each update.
* Keys: some member carries the item, in the grid or on the doll; not used up. "Locked: it takes the Crypt key";
  opening with it: "The Crypt key opens it". Items lie nowhere in the world yet, so the crypt key is in Gintaras's
  starting gear; `bin/game --without ITEM` takes it away for the locked play-test.
* The mesh has a still part (built once) and a moving part (the movers' sectors and every wall on or joining their
  edges), rebuilt and re-uploaded (GL_DYNAMIC_DRAW) only on frames a mover moved. Wall pieces facing a moving ceiling
  hang from it: their texture moves up with the door.
* A switch's hint on the message line ("A switch: F to pull"); doors and secret walls give none (it would give
  secrets away). New textures: `door_iron` (the locked door, with a keyhole), `switch_granite` (a lever plate, for a
  1 m wall with `offset 0.5,0`). Movers save nothing yet (no save format).
* Content: the corridor's plank door (`return 5`); the lift in the hall's north-west corner up to the gallery (`step`,
  1.5 m/s), its switches in an alcove south of it and in the gallery's west wall; the crypt's iron door (`key
  crypt_key`); a secret wall in the entry room's east wall to a closet with a torch.

## Play-test

`bin/game --play tests/play/map-movers.txt`

* Walk north to the plank door in the corridor, F: it lifts into the ceiling; walk through; it shuts by itself after
  5 s (stand in it: it stops above you and goes back up).
* In the hall, step onto the lift in the north-west corner: it carries you up to the gallery; step off north, step on
  again: it takes you down. The switch in the alcove south of it (and the one in the gallery's west wall) calls it.
* Down the ramp west of the entry, the iron door at its foot, F: "The Crypt key opens it" (Gintaras carries it, I on
  him shows it). Run again with `bin/game --map content/maps/test-dungeon --without crypt_key`: "Locked: it takes the Crypt key", and it stays shut.
* In the entry room, face the middle of the east wall, F: a piece of wall lifts away to a closet with a torch.
