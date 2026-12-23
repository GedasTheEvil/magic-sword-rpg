# The bog cave: the dead's lair under Raganu raistas, the Fighter's proof of bravery

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [bog-dead](bog-dead.feature.md) first.

## Idea

The user, 2026-12-20: the bog's dead (plan [bog-dead](bog-dead.feature.md)) are plain monsters in Raganų
raistas, and the bog hides a cave: clearing it is the Fighter's promotion quest, "Proof of bravery" (plan
[promotion-quests](../promotion-quests.feature.draft.opus.md)).

## Plan

* A dungeon map `content/maps/dungeons/bog-cave/` (the bat cave's way, plan bat-cave): its mouth in the deepest part of
  Raganų raistas, a few wet rooms and passages, standing black water, roots through the ceiling, a last chamber where
  the dead are thickest (the third tier, the ghost, leads them). `bin/mapcheck` clean.
* The door from Pagirys (a cave mouth decor) and back. Its monsters the bog-dead rows; dead stay dead (map state).
* The quest goal: `kill bog-cave` (every monster on the map), given by the Fighter's promotion giver (plan
  promotion-quests); met even before it is given, as every `kill` goal.
* Harder than the bat cave: a party around level 10 (the promotion's level).
* Something to find at the end (a little gold, an item once plan monster-loot is in).

## As built (2026-12-23)

* The mouth: a hummock raised at the south shore of the bog's deepest pool, the `cave_door` in it, over the water.
* Standing water is new indoors: `water HEIGHT` in `indoor.map`, one height for the map, never deeper than 1 m. The dead
  lie under it, their bodies float, the steps sound as wading, the minimap shows it.
* New: textures `bog_wall`, `bog_floor`, `bog_ceiling`; the decor `roots_hanging`.
* 9 drowned men, 4 bog walkers, 3 ghosts; the last chamber has 7 of them, two ghosts at its far end.
* The find at the end is what those carry (plan monster-loot): gold from each, and at least one item from the last
  chamber in about 98 of 100 visits. No chest.
* Balance, by a simulated fight (30 runs, not kept): a plainly equipped level-10 party that stands still, casts only
  Fire Bolt and never heals, rested before each room, wins the last chamber in 21 of 30; not rested, in 7 of 30.
  Potions, healing, Turn Undead and stepping back are left out of it.
* `kill bog-cave` is proven by a unit test (`tests/unit/bog_cave_test.cpp`); the quest is plan promotion-quests'.

## Play-test

* `bin/game --play tests/play/bog-cave.txt`: by the deepest pool, a level-10 party; the hummock with the plank door is
  ahead. The pool's own dead rise as you pass.
* F enters: a peat cave, roots through the ceiling, black water from the first room on; the dead get up out of it.
* On through the flooded passage, the root chamber and the narrow way: in the last chamber they are thickest, two
  ghosts at its far end. Search the bodies: gold, and an item or more.
* Leave and come back: the dead stay dead. No quest message yet: nobody gives the quest.
