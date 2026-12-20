# Kernavė's duke: the hall on the hill, Vytenis, the letter handed over

Status: draft 2026-12-20, size M, needs [kernave-city](kernave-city.feature.draft.opus.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.draft.opus.md) (2026-12-20). The duke's hall on the highest hill fort,
the duke and his people, and the end of the opening quest: the party hands over the duke's letter.

## Plan

* The hall: a timber castle in a palisade on the highest hill fort, up the ramp road kernave-city shaped; a new
  model (Blender 5, docs/modeling.md), a door to its building screen (`buildings.tsv`).
* People (`npcs.tsv`, Lithuanian-sounding names of our own; the user, 2026-12-19): the duke **Vytenis**; his steward
  Daugirdas (the gate and the hall's door); the town's gate guard. The duke's talk until plan dukes-errand: a greeting
  and topics (the invitation, the lands, the peoples he invited; the devil worshippers not yet: game-lore.md).
* The letter (the user, 2026-12-20): Daugirdas lets the party in to the duke only when it holds the letter (or has
  given it). The duke takes it: quest `answer_call` (quests.tsv, plan invitation-letter) done, reward 1000
  experience, no gold; its `done` text the duke's thanks and a hint that he will have a task for such travellers.
  The errand itself (unlocked by this quest) is plan dukes-errand.
* Unit tests: the steward's gate (with, without, after the letter); a scenario: the letter handed over.

## Play-test

* Up the ramp to the hall: without the letter Daugirdas turns the party away; with it he lets it in. The duke takes
  the letter: 1000 experience each, the quest among the done ones in the log.
