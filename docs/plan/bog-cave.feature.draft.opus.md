# The bog cave: the dead's lair under Raganu raistas, the Fighter's proof of bravery

Status: draft 2026-12-20, size M, needs [bog-dead](bog-dead.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20: the bog's dead (plan [bog-dead](bog-dead.feature.draft.opus.md)) are plain monsters in Raganų
raistas, and the bog hides a cave: clearing it is the Fighter's promotion quest, "Proof of bravery" (plan
[promotion-quests](promotion-quests.feature.draft.opus.md)).

## Plan

* A dungeon map `content/maps/dungeons/bog-cave/` (the bat cave's way, plan bat-cave): its mouth in the deepest part of
  Raganų raistas, a few wet rooms and passages, standing black water, roots through the ceiling, a last chamber where
  the dead are thickest (the third tier, the ghost, leads them). `bin/mapcheck` clean.
* The door from Pagirys (a cave mouth decor) and back. Its monsters the bog-dead rows; dead stay dead (map state).
* The quest goal: `kill bog-cave` (every monster on the map), given by the Fighter's promotion giver (plan
  promotion-quests); met even before it is given, as every `kill` goal.
* Harder than the bat cave: a party around level 10 (the promotion's level).
* Something to find at the end (a little gold, an item once plan monster-loot is in).

## Play-test

* A play script at the cave mouth with a level-10 party: in, through the rooms, the last chamber; once empty, the
  message "Quest goal met" (given) or nothing until the quest is given.
