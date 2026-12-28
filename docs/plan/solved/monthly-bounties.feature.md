# The month's bounty: a monster to kill, paid by the elder or the steward

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-28, size M, needs nothing first.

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
gap in plan [bandits-thieves](bandits-thieves.feature.md) are left: a month or two of every bounty, more in practice.
**Check it when the lairs are built**, before anything of plan [fort-buildings](../fort-buildings.feature.draft.opus.md)' prices is changed.

## Built (2026-12-28; the agent's choices, open to change)

* A click on the tile takes the bounty, as it does a quest. The tile: "Bounty of 400 gold: Pack leader"; paid: "The month's bounty".
* The month's monster is drawn when its giver is first asked in that month, from a random stream of its own in the save. Taken late in May it counts as
  May's and may run into June; June's can be had once it is paid or gone.
* It never vanishes while the party has it within 60 m or fights it; killed then, it still counts. Whoever strikes last, a guard too, the gold is the party's.
* The giver tells the paces too ("in the woods, some 250 paces to the north-east") and the days left. The Awards page's current quests hold the taken ones.
* The place keeps more off than asked: 80 m from the region's start and the plots, 30 m from other monsters, 24 m from the edge, no road, dry ground. Read
  from the map as it is, so new doors, walkers and plots need nothing here.
* It goes back to its place from a chase and a flight (the map's own settle where they lost the party). The bog's dead stand there instead of lying hidden.
* Medvėgalis: Eirimas, the chief's steward (Olden tongue and Baltic; Žygaudas' portrait).
* Left for later: "What it is worth" is to be checked when the lairs are built; no price was changed.

## Play-test

* `bin/game --play tests/play/monthly-bounties.txt`: before Vaidotas' door, level 5. In: his tile names the month's monster and its gold. Take it.
* Go where he says and find it: right-click it ("Bounty" on its picture), kill it: "The bounty is earned".
* Back to Vaidotas for the gold; I, then A: "Bounties collected: 1, ..." under Quests. Ask him again: "Come back next month."
* R until 1 June (it is 30 May): another monster, never the same.
