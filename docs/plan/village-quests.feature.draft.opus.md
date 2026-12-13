# The first quests: gather, the rats in the granary, the bats

Status: draft 2026-12-13, size L, needs first: [village-npcs](village-npcs.feature.draft.opus.md), [foraging](foraging.feature.draft.opus.md), [bat-cave](bat-cave.feature.draft.opus.md), [monster-combat](monster-combat.feature.draft.opus.md).

## Idea

The first map's easy quests ([design.md](../design.md#first-map)), the introduction that teaches the game without a
tutorial: gather mushrooms, berries and herbs; clear the rats from the granary; drive the bats from the cave.

## Plan

* Quest state: a quest table (id, giver, text, goal, reward: gold, xp, an item), the party's quests (given, done),
  awards with MM's message. A quest log page (MM's "Current quests" list): on the character screen or its own key.
* Topics (plan village-npcs) that give a quest, check its goal and reward it.
* The quests:
  * Herb woman: bring N chanterelles and N bilberries (plan foraging), reward gold and a first potion recipe or a
    potion.
  * Elder (or the granary's owner): kill the rats round the granary (all of them, counted by the map's monsters),
    reward gold and xp.
  * Smith or hunter: clear the bats from the cave (plan bat-cave), reward a weapon.
* Unit tests: giving, goals, rewards, a quest not given twice.

## Play-test

* `bin/game` in the village: take the three quests, do them, return; the rewards land, the log marks them done.
