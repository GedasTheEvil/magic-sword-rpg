# The fire proving grounds: a dungeon in Pagirys, the Proof of fire

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [spell-scrolls](spell-scrolls.feature.md) first.

## Idea

The user, 2026-12-20: the first of the Sorcerer's four dungeons (plan [sorcerer-proofs](../sorcerer-proofs.feature.draft.opus.md)),
in Pagirys: the fire proving grounds. The Proof of fire lies at its end. Its puzzles need Fire Bolt; its monsters
have no fire resistance, so fire wins here.

## Plan

* A dungeon map `content/maps/dungeons/fire-proving-grounds/` (the bat cave's way), its entrance somewhere in Pagirys
  away from the village (agent's choice: under the hill fort Ąžuolkalnis fits, an old place of the fire keepers).
* **Puzzles that need Fire Bolt** (the user: the spell is required): a new trigger, a spell hitting a marked thing.
  Agent's first set: a wall of dry roots or a thick web across a passage that burns away when hit by a Fire Bolt; cold
  braziers that, all lit by bolts, open a door (the `use` triggers' and movers' way, map syntax in `bin/mapcheck`).
  `bin/mapcheck` checks every needed spell is named so the route is known; a scroll (plan
  [spell-scrolls](spell-scrolls.feature.md)) from the Guild of Fire in Laumkiemis serves a party with no
  Sorcerer.
* **Monsters:** fire resistance 0, strong against the other schools and weapons (a resistance to physical, air,
  water, earth): agent's choice of rows, the bog-dead or reused models renamed, a tier above the bat cave.
* **The Proof of fire:** a quest item in the last room.
* Unit tests: the burn trigger by Fire Bolt only, the brazier set opening the door.

## Built

* The door: the south foot of Ąžuolkalnis, a trodden path from the ramp road's foot, two keepers' posts and a cold bowl.
* The dungeon: the hall of the first fire (lit), the way north shut by dry roots, the root chamber, the hall of the three
  cold bowls, the stone door they open, the sanctum with the Proof of fire (`proof_of_fire`, item line id `proof`). An optional
  nook behind more roots. Four Fire Bolts to the Proof, five for everything. No way ever shuts behind the party.
* **Spell marks**: the new `mark` line of indoor.map (design.md, Maps, Spell marks), for any bolt or sparks spell, so the
  water, earth and air dungeons need no new code. Struck marks are saved (tag `mark`; an older save: none).
* `bin/mapcheck` walks through the marks, notes the spell needed, fails on a mark out of reach or a door that could shut.
* Monsters: withered man (36 health) and withered keeper (64), the bog's dead's models with dried-out textures: fire 0,
  weapons 35 % (first 50; tuned by a simulation of the whole way), air, water, earth 75 % resisted. 12 and 4, about 2000 experience.
* Hint lines name the spell ("a Fire Bolt would burn them"), so nobody is lost at the roots.

* How hard (2026-12-23, a level-10 party; the rules played over 24 and 12 seeds, standing and fighting in the open, resting between
  rooms): with a Sorcerer about 30 Fire Bolts and one or two rests, 1 run in 24 lost; without one two rests, 2 in 12 lost.
  Without any rest nobody gets through standing in the open. The play parties now wear armour and carry bows.

## Play-test

* `bin/game --play tests/play/fire-proving-grounds.txt`: before the door, a party of level 10, Eglė with Fire Bolt (4, then
  Z). In, past the burning bowl north to the dry roots: Fire Bolt burns them away.
* West of the root chamber the three cold bowls: a Fire Bolt at each; with the third the sun-sign door rises. Behind it the
  Proof of fire on its stone (Space).
* The withered get up as you come near: Fire Bolt hurts them, swords two thirds as much, other elements hardly.
* Leave and come back, save and load: the roots stay burnt, the bowls lit, the door open.
* `bin/game --play tests/play/fire-proving-grounds.scrolls.txt`: no Sorcerer, Darius with five Fire Bolt rune sticks gets through.
