# The fire proving grounds: a dungeon in Pagirys, the Proof of fire

Status: draft 2026-12-20, size M, needs [spell-scrolls](spell-scrolls.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: the first of the Sorcerer's four dungeons (plan [sorcerer-proofs](sorcerer-proofs.feature.draft.opus.md)),
in Pagirys: the fire proving grounds. The Proof of fire lies at its end. Its puzzles need Fire Bolt; its monsters
have no fire resistance, so fire wins here.

## Plan

* A dungeon map `content/maps/dungeons/fire-proving-grounds/` (the bat cave's way), its entrance somewhere in Pagirys
  away from the village (agent's choice: under the hill fort Ąžuolkalnis fits, an old place of the fire keepers).
* **Puzzles that need Fire Bolt** (the user: the spell is required): a new trigger, a spell hitting a marked thing.
  Agent's first set: a wall of dry roots or a thick web across a passage that burns away when hit by a Fire Bolt; cold
  braziers that, all lit by bolts, open a door (the `use` triggers' and movers' way, map syntax in `bin/mapcheck`).
  `bin/mapcheck` checks every needed spell is named so the route is known; a scroll (plan
  [spell-scrolls](spell-scrolls.feature.draft.opus.md)) from the Guild of Fire in Laumkiemis serves a party with no
  Sorcerer.
* **Monsters:** fire resistance 0, strong against the other schools and weapons (a resistance to physical, air,
  water, earth): agent's choice of rows, the bog-dead or reused models renamed, a tier above the bat cave.
* **The Proof of fire:** a quest item in the last room.
* Unit tests: the burn trigger by Fire Bolt only, the brazier set opening the door.

## Play-test

* A play script at the entrance with a Sorcerer who knows Fire Bolt: burn the roots, light the braziers, the door
  opens, the Proof of fire in the last room. A Fighter with scrolls gets through too.
