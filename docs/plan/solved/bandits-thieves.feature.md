# Bandits and thieves: the first human enemies

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size L, needs nothing first.

## Idea

The user, 2026-12-28: more dungeons that bring in gold when raided, such as a bandit lair and a den of thieves, with bandits and thieves as enemies, and quests
that ask for an item from them. These are the first ones, for the low to the middle game. This plan is the enemies; each lair is a plan of its own:
[bandit-camp](../bandit-camp.feature.draft.opus.md), [den-of-thieves](../den-of-thieves.feature.draft.opus.md),
[river-pirates](../river-pirates.feature.draft.opus.md), [robber-knight](../robber-knight.feature.draft.opus.md),
[bandit-lair](../bandit-lair.feature.draft.opus.md).

Why (the gap analysis of the same day, estimates): the game brings about 13 000 gold before the raid, mine and proving grounds included; the fort's four
buildings and the training to level 12 ask for about 45 000. The main quest alone brings a party to about level 6, Vilkakalnis is tuned for 9.

The lairs (levels and gold the agent's, shown to the user):

| Lair | Region | Level | Gold in all, about |
|---|---|---|---|
| bandit-camp | Pagirys | 4 to 5 | 1500 |
| den-of-thieves | Kernavė | 6 to 7 | 4000 |
| river-pirates | Belozersk | 8 | 5000 |
| robber-knight | Ritterburg | 9 | 5000 |
| bandit-lair | Medvėgalis | 9 to 10 | 5000 to 7000, and the items; 4000 more from the giver |

## Rule (the agent's, open to change)

* Two families in `monsters.tsv`, three tiers each, people of no land and no faction: killing them moves no reputation, no guard minds.

  | Id | Name | Level of the party | Health | What it does |
  |---|---|---|---|---|
  | `bandit` | Bandit | 4 | 40 | club or axe, comes near |
  | `bandit_archer` | Bandit archer | 6 | 45 | a bow, keeps away |
  | `bandit_captain` | Bandit captain | 9 | 130 | sword and shield, never flees; one a lair |
  | `thief` | Thief | 5 | 32 | a knife, quick |
  | `thief_cutthroat` | Cutthroat | 7 | 55 | a poisoned knife |
  | `thief_master` | Master thief | 9 | 95 | throws knives; one a lair |

* **Gold**: bandits 4d10 to 15d10, thieves 3d10 to 12d10, and `treasure` of levels 1 to 3, as the nykštukai and the guards. They carry what they wear.
* **No stealing**: thieves do not take gold away from the party (the user, 2026-12-28).
* They speak: a shout when they see the party. No talk screen.

## Plan

* Models: one skinned `.glb` for each family on the villagers' body, gear and coats by tier, as `nykstukas.glb` does it. Looks of all three
  peoples mixed: deserters and men without a lord. Not the devil worshippers' looks; build the archer and the thrower so that plan
  [saturn-signs](../saturn-signs.feature.draft.opus.md) can use the same clips.
* An archer who keeps his distance: check what `shy` and `shot` do already.
* Tests: the archer, the poisoned knife, the gold they carry, a hit that leaves the party's gold alone, no reputation moved. `tools/balance.py` for the levels above.
* Docs: design.md (Monsters, Combat), game-lore.md (Creatures), glossary.md.

## As built (2026-12-28)

* `shy` is the timid animals' alone, and a `shot` came nearer between its shots: a new column `keep` holds the archer at his distance. New too: `missile` (the thrown
  knife) and `shout`.
* The bandit has the club alone (the archer strikes with the axe). The clips for other people: `draw_bow` and `fling` in `outlaws.py`.
* `bin/balance test-outlaws=LEVEL`, a plain party with no magic at each one's level (its blows to bring one member down; the four's seconds to kill it):
  bandit 12, 5 s; archer 13, 6 s; captain 8, 25 s; thief 16, 5 s; cutthroat 16, 9 s; master 11, 16 s. One of each, one after the other: 121 % of the
  party's health at level 6, 90 % at 9.

## Play-test

* `bin/game --play tests/play/bandits-thieves.txt`: a level-7 party on test-outlaws, the bandits 50 m ahead to the left, the thieves to the right. Turn mode (Enter)
  holds them still to look.
* At 15 m: can you tell the two families apart, and the three of each?
* Do the thieves feel quicker than the bandits? Does the archer keep away, back off, and can you still catch him? The master's knives?
* Their shouts and sounds. Does the cutthroat's poison come too often? No gold gone after a fight with the thieves.
