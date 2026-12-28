# The month's bounty: a monster to kill, paid by the elder or the steward

Status: draft 2026-12-28, size M, needs nothing first.

## Idea

The user, 2026-12-28, after Might and Magic 8: the elder or the castle's steward gives the month's bounty: kill a monster that came into the territory. Once the quest is
taken, the monster is placed somewhere on the map, never in the town. Killed, it brings gold by its strength. It goes on month after month, and the
Awards page says how much money the party has collected from bounties.

It is the game's first gold that does not run out: kills stay dead and chests open once.

## Rule (what is not above: the agent's, open to change)

* **Who gives it**, one a region:

  | Region | Giver |
  |---|---|
  | Pagirys | Vaidotas, the elder |
  | Kernavė | Daugirdas, the duke's steward |
  | Medvėgalis | the chief's steward, a new person in his hall |
  | Ritterburg | Brother Ludger, the commander's scribe |
  | Belozersk | Tverdislav, the prince's boyar |

* **One bounty a region and calendar month.** Asked again after the reward: "Come back next month." The tile names the monster and the gold before it is taken.
* **It lasts to the month's end, and 14 days at the least.** Not killed by then: the monster has moved on, no penalty. Killed in time: the gold waits
  as long as it takes.
* **The gold**: twice the monster's experience, rounded to 50, from 200 to 2000 (a pack leader 400, a bog ghost 650, a giant bear 2000). Nothing is
  added to the experience of the kill, and no reputation, so that it does not run up without end.
* **Which monster**: a table `content/tables/bounties.tsv` (region, monster, the party's lowest level). Drawn from the rows the party's level allows, not the same
  twice running. No monster of the desert, no sort the region could not have.
* **The Awards page**: one line under Quests, "Bounties collected: 7, 3450 gold", for all four.

## Plan

* The state in the save, with a default for old ones: a region's month, monster, place, taken / killed / paid; the count and the sum.
* **The place** is drawn when the bounty is taken: walkable, reachable from the region's start (the walk grid), at least 80 m from every walker's place, door and
  road's end, not in a sacred forest, not within 60 m of the party. The giver names the direction ("in the woods, north-east").
* The monster is one more than the map's own, with a key of its own, so a map quest ("kill every rat") does not count it. It has a mark of its own in the
  monster info box: "Bounty".
* It does not wander into the town: its `wander` stays round its place; chasing the party it may.
* Tests: the draw by month and level, the lapse, the 14 days, the gold's limits, the place (every region, 1000 draws), the kill in time and paid late, the save
  and an old save, the Awards line. A seeded random stream, so that a test can repeat it.
* Docs: design.md (Quests, Time, UI), glossary.md, testing.md.

## What it is worth

About 600 gold a bounty, five regions: at most 3000 a month, in fact less, for the roads take days. The fort's buildings take 10 to 20 days each, so
two or three rounds fall into that time. The five lairs bring about 21 500 gold and their quests 6900 more, so some 4000 of the
gap in plan [bandits-thieves](bandits-thieves.feature.draft.opus.md) are left: a month or two of every bounty, more in practice.
**Check it when the lairs are built**, before anything of plan [fort-buildings](fort-buildings.feature.draft.opus.md)' prices is changed.

## Play-test

* `tests/play/monthly-bounties.txt`: Laumkiemis, level 5: take Vaidotas' bounty, find the monster by his words, come back for the gold; the Awards page. Ask
  again; rest into the next month; another one.
