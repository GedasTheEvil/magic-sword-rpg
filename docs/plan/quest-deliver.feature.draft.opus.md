# Quests: a deliver goal, a needs chain and an advance

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

Split from [dukes-errand](dukes-errand.feature.draft.opus.md) (2026-12-20): the quest rules the errand needs, as quests.tsv columns and goal
kinds, usable by any later quest.

## Plan

* Note (plan kernave-duke, 2026-12-21): quests.tsv already has a `to` column (`QuestRow::to`, `questHolder`): the
  person a bring goal is taken to, whose talk shows the tile once the quest is given. A deliver goal may build on it
  (`bring ITEM 1` with a `to`) instead of a new goal kind; the implementer's choice.
* New goal kind (quests.tsv, src/rules/quests.h): `deliver ITEM NPC` (the item handed to another person than the
  giver, taken from the grid at the talk; the recipient shows a tile for it).
* A quest's `needs QUEST...` column: given only once those are done.
* An `advance` column (the user, 2026-12-20): gold to the purse when the quest is taken, once.
* Save games: a delivered item's state saved (a new tag, a default for old saves; development.md Save games).
* Unit tests: the deliver goal, the needs chain, the advance paid once at taking; docs: design.md Quests.

## Play-test

* A test quest in a scenario: taken (advance paid), delivered to another person, done; a needed quest hidden until
  its need is done.
