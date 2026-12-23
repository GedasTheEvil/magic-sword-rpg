# Quests: a deliver goal, a needs chain and an advance

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Split from [dukes-errand](../dukes-errand.feature.draft.opus.md) (2026-12-20): the quest rules the errand needs, as quests.tsv columns and goal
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

## As built (2026-12-22)

* No goal kind of its own: `bring ITEM N` with a `to` person is the delivery (the note's option), so nothing new is
  saved.
* `needs`: quest ids apart by spaces; an unknown one, itself or a circle is an error of `bin/tablecheck`.
* `advance`: paid in `talkQuest` when the quest is taken; the message line says it.
* The play-test's test quest: unit tests on a test table (`quests_test.cpp`), no made-up quest in the shipped table.

## Play-test

Little to see until the first errand uses it (plan [dukes-errand](../dukes-errand.feature.draft.opus.md)); the rules are
covered by unit tests on a test table.

* `bin/game --play tests/play/quest-deliver.txt`: enter, talk to the duke: he takes the letter as before, the quest is done.
* In Laumkiemis Žieda, Vaidotas and Eitvilas offer their quests as before.
