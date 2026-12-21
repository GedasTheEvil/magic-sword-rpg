# Kernavė's duke: the hall on the hill, Vytenis, the letter handed over

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [kernave-city](kernave-city.feature.md), [duke-castle](duke-castle.feature.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). The duke's hall on the highest hill fort,
the duke and his people, and the end of the opening quest: the party hands over the duke's letter.

## Plan

* The hall: in the duke's castle (plan [duke-castle](duke-castle.feature.md)), its door to the hall's
  building screen (`buildings.tsv`).
* People (`npcs.tsv`, Lithuanian-sounding names of our own; the user, 2026-12-19): the duke **Vytenis**; his steward
  Daugirdas (the gate and the hall's door); the town's gate guard. The duke's talk until plan dukes-errand: a greeting
  and topics (the invitation, the lands, the peoples he invited; the devil worshippers not yet: game-lore.md).
* The letter (the user, 2026-12-20): Daugirdas lets the party in to the duke only when it holds the letter (or has
  given it). The duke takes it: quest `answer_call` (quests.tsv, plan invitation-letter) done, reward 1000
  experience, no gold; its `done` text the duke's thanks and a hint that he will have a task for such travellers.
  The errand itself (unlocked by this quest) is plan dukes-errand.
* Unit tests: the steward's gate (with, without, after the letter); a scenario: the letter handed over.

## Done

* The hall's door (`door ... screen duke_hall`) and its building screen (buildings.tsv `duke_hall`).
* People: Duke Vytenis and his steward Daugirdas in the hall, the guard Budvydas a walker inside the south gate (a new
  walker model `guard_1`); all speak Baltic and Olden. Portraits by tools/portraits.py --npcs (`kernave` group, new in
  media_check.py and development.md). Talk in `content/talk/kernave/`: the duke's topics (his letter, the hill fort,
  the peoples, Kernavė), the steward's (the castle, the letter), the guard's (the duke's hall, the town, the road).
* The steward's gate: a talk file's `admit GATE...` lines (`Talk::admits`, `admitted`, talk_options.h): the duke shows
  on the hall's screen only while one holds (`admit item:invitation_letter`, `admit quest:answer_call:done`).
  Daugirdas, alone without it, turns the party away; with it, or after, his gated greetings let it in.
* The letter: quests.tsv's new `to` column (`QuestRow::to`, `questHolder`): the person whose talk shows the tile
  once the quest is given (the giver's before; empty: the giver). `answer_call` gets `to vytenis`, 1000 experience,
  no gold, the duke's thanks and the hint of a task. No save change (the quest's progress is the same).
* Scenario setup `without ITEM` (as `--without`), for the start without the letter.
* Unit tests: quests_test (`to`, the duke takes the letter), talk_options_test (`admit` parse and checks, the steward's
  gate with, without and after the letter). Scenarios: `kernave-duke` (the letter handed over), `kernave-duke-away`.

## Play-test

`bin/game --play tests/play/kernave-duke.txt` (with the letter), `bin/game --play tests/play/kernave-duke.without.txt`

* Without the letter: up the ramp to the hall's door: Daugirdas alone, he turns the party away.
* With it: Daugirdas and the duke; pick Vytenis, take "Answer the duke's call": 1000 experience each, the quest
  among the done ones on the Awards page; Daugirdas then says "Welcome back".
* The guard Budvydas inside Kernavė's south gate: his directions to the duke's hall.
