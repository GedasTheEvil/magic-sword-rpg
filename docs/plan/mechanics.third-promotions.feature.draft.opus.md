# The third promotions: the rule, the pay, the gate by path

Status: draft 2026-12-27, size M, needs [path-choice](solved/path-choice.feature.md) first.

## Idea

Split off plan path-choice, which builds the mechanism only: a quest's reward `promote CLASS path` moves a tier 2 class on to the tier 3 row of the party's path. No quest uses it yet.
Grilled with the user 2027-01-02 and split: this plan is what all of them share and can be built before the oath; each quest is a plan of its own.

## The quests

| Class | Pagan | Christian |
|---|---|---|
| Fighter | [promotion-leitis](quests.promotion-leitis.feature.draft.opus.md): Skirmantas, then Vilgaudas | [promotion-paladin](quests.promotion-paladin.feature.draft.opus.md): Sieghard, then Gerold |
| Hunter | [promotion-girinis](quests.promotion-girinis.feature.draft.opus.md): the forest's keeper | [sacred-forest-hunt](quests.sacred-forest-hunt.feature.draft.opus.md): the Order |
| Missionary | [fort-temple](looks.fort-temple.feature.draft.opus.md): Almantas | [fort-temple](looks.fort-temple.feature.draft.opus.md): the archbishop |
| Sorcerer | [promotion-sorcerer](quests.promotion-sorcerer.feature.draft.opus.md): Tarvydas | [promotion-sorcerer](quests.promotion-sorcerer.feature.draft.opus.md): Ludger |
| Herbalist | [promotion-ziniuonis](quests.promotion-ziniuonis.feature.draft.opus.md): Milda | [promotion-master-alchemist](quests.promotion-master-alchemist.feature.draft.opus.md): the infirmarian |

## Rule (the user)

* **What they are about** (2027-01-02): the class's own ideal, proven by several deeds. The giver is on one side and biased; it is not a proof of whose side the party is on.
* **The test**: where a giver asks for something slightly wrong, refusing is the proof. The wrong choice is a detour, never a lost promotion, and the right one is never punished.
* **The devil worshippers** have a light influence, a clue in one stage, never the target.
* **The givers** sit in Ritterburg or Medvėgalis (2026-12-23), but for the Leitis' oath, in Kernavė. The second tier's quest comes first.
* **The level**: base 25 (2027-01-02), no gate by level; fights for 25 to 28.
* **The pay** is the promoted one's first of all: three levels from 25, **78 000**, for each member of the class; two levels, **51 000**, for everyone else. 51 000 is split over the stages
  for all four, the 27 000 more come with the last stage for the class alone. Two of the class both get it.
* No member of the class: 51 000 each and the honorary award for all four.
* 3000 gold with the last stage, none from Milda and the forest's keeper; +3 with the giver's side (the agent's, the user took it up).

## Plan

* The **gate**: a quest row offered only on a given path. `promote CLASS path` alone opens on either, so both sides' givers would offer it.
* The **class's experience**: a quest reward for the members it promotes alone, on top of `experience`; the reward's message names both. Plan [level-curve](balance.level-curve.feature.draft.opus.md) uses it for the second tier.
* `awards.tsv`: `promotion_<row>` and `honorary_<row>` for every tier 3 row (the table check asks for them).
* Until the first quest is built: a test table's rows.
* Tests: offered on its path alone; not before the second tier's quest; the experience by class, two of a class, none; the honorary award; the dead get none, as ever. Docs: design/quests.md.

## Play-test

* None of its own in the game: play-tested with the first quest built. Until then a script with a test quest at its reward: one member rises three levels' worth, three rise two.
