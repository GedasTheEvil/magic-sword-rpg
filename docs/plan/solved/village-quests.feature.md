# The first quests: gather, the rats in the granary, the bats

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs first: [village-npcs](village-npcs.feature.md), [foraging](foraging.feature.md), [bat-cave](bat-cave.feature.md), [monster-combat](monster-combat.feature.md).

## Idea

The first map's easy quests ([design.md](../../design.md#first-map)), the introduction that teaches the game without a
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

## Done

* `content/tables/quests.tsv` (src/rules/quests.h): giver, title, award, goal (`bring ITEM N...`, `kill MAP
  [MONSTER...]`), gold, experience, item, the offer, waiting and done texts, the log line; checked at load and by
  bin/tablecheck.
* The giver's tiles after their topics (link_screens): offer, waiting, reward, thanks; a kill goal met on its map
  (sticky, given or not; "Quest goal met: back to X"); rewards to all (experience to the living), the item needs room.
* The log: "Current quests" on top of the Awards page (a right-click: the offer); done ones under Quests.
* The three: Žieda (5 chanterelles, 5 bilberries: gold, a healing potion), Vaidotas (the rats: gold), Eitvilas (the
  bat cave: gold, his bow). Design: design.md Quests.
* Scenario setup `quest ID`, fields `quests`, `quests_done`. Unit tests: tests/unit/quests_test.cpp; scenarios
  tests/scenarios/solved/village-quests.txt, village-quests-rats.txt.

## Play-test

`bin/game --play tests/play/village-quests.txt` (the village); the bats' end: `bin/game --play
tests/play/village-quests.bats.txt` (the quest taken, at the cave's door):

* Žieda (west of the yard), Vaidotas (north) and Eitvilas (the tavern): each has a quest tile after the topics; a
  click gives it ("New quest: ..."), again asks for it.
* I, Awards: "Current quests" lists them; a right-click shows what was asked.
* Kill the rats by the granary: "Quest goal met: back to Vaidotas"; his tile pays 150 gold and the experience.
* Pick 5 chanterelles and 5 bilberries (east of the river), bring them to Žieda: taken, her potion and gold.
* Clear the bat cave, back to Eitvilas: his bow; the Awards page lists the three quests done.
