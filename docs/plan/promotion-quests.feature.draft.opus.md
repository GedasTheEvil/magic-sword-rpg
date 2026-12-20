# Second-tier promotion: a quest per class

Status: draft 2026-12-20, size M, needs [kernave-city](kernave-city.feature.draft.opus.md), [bog-cave](bog-cave.feature.draft.opus.md) first.

## Idea

Found 2026-12-20: the classes have three tiers ([design.md](../design.md#party): the second by a quest, the third
by the path), the promotion awards exist (`awards.tsv`, `promotion_*`), but nothing changes a character's class.
This plan builds the promotion and the five second-tier quests.

## Plan

* The mechanism: a quest's reward `promote CLASS_ROW` moves every party member of the class's tier-1 row to its tier-2
  row (MM's: the whole party's members of that class), gives the award, counts the new row's health and mana back
  over the levels (as plan tier3-perks says), raises the class's skill maximums. The Stats page shows the new name.
* Five quests (`quests.tsv`), one per class, givers in Kernavė (agent's default; Laumkiemis is too small): Fighter
  to Champion, Hunter to Tracker, Missionary to Cleric, Sorcerer to Elementalist, Herbalist to Alchemist. Each a
  real task (kill or bring) in Pagirys, the bat cave or a new spot, a level the party reaches around 10 (agent's
  default); the texts our own.
* The third tier by the path: plan [path-choice](path-choice.feature.draft.opus.md).
* Save: the class row is saved; the award too. No new tag expected.
* Unit tests: the promotion of the right members only, the counted-back health and mana, the award.

* The Fighter's (the user, 2026-12-20): "Proof of bravery", clear the bog cave (plan
  [bog-cave](bog-cave.feature.draft.opus.md)), a `kill` goal on its map.

## Open questions

* The other four quests' content and the givers: the agent drafts them, the user reviews.

## Play-test

* A play script with a Fighter at the quest's end: the reward promotes him to Champion, the Stats page shows it.
