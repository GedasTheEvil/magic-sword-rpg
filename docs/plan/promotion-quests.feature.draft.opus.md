# Second-tier promotion: a quest per class

Status: draft 2026-12-20, size M, needs [kernave-city](kernave-city.feature.draft.opus.md), [bog-cave](bog-cave.feature.draft.opus.md), [alchemy-elements](alchemy-elements.feature.draft.opus.md) first.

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
* The Herbalist's (the user, 2026-12-20), the simplest: "Spirit of Alchemy", tied to the Alchemy skill. A `bring`
  goal: one potion of each of the 5 basic colours (sky-blue, rose, yellow, white, dark: reagent in a bottle), 5
  potions of normal rank (default: one of each different normal mix in `alchemy.tsv`), one of every expert-rank mix,
  and 2 master-rank potions (two different). At promotion time the Herbalist is not a master yet: the party buys the
  master potions (a town's alchemist shop) or finds them (agent's default: the last chamber of the bog cave, plan
  bog-cave, and a Kernavė shop). The goal reads the ranks from `alchemy.tsv`, so new rows change it without code.
  Giver: the herb woman Žieda in Laumkiemis (agent's default; she teaches alchemy expert, plan rank-trainers).

## Open questions

* The other three quests' content and the givers: the agent drafts them, the user reviews.

## Play-test

* A play script with a Fighter at the quest's end: the reward promotes him to Champion, the Stats page shows it.
