# The month's parcel: carry a merchant's goods to another town

Status: draft 2027-01-02, size M, needs nothing first.

## Idea

The user, 2027-01-02: a courier's quest. A merchant gives the party one item to bring to another merchant in another city, for a few coins and a little experience. Made by the game once a month,
like the bounty, so that the party has a small way to make small money. Less than 100 gold. The rules below were proposed by the agent the same day, and the user liked them.

## Rule

* **One parcel a town and calendar month**, drawn when its giver is first asked in that month. At most five a month, under 500 gold in all: the bounties (200 to 2000 each) stay the main income.
* **Who gives it, and what**: one trader a town, each with goods of their own, so the party never carries two of the same parcel (the people and goods: the agent's choice, open to change):

  | Region | Giver | Goods |
  |---|---|---|
  | Pagirys | Tautvydas, the smith | a bundle of knife blades |
  | Kernavė | Saulius, the market | a bale of linen |
  | Medvėgalis | Rimtautas, the trader | a cake of wax |
  | Ritterburg | Dieter, the merchant | a sealed box of spices |
  | Belozersk | Zavid, the stores | a sack of salt |

* **To whom**: a random trader of another town, not the same one twice running. Only towns the party has been to, and Kernavė always: a new party knows Laumkiemis alone, and the duke's letter
  sends it to Kernavė anyway. Never the fort. The receiver pays.
* **The pay** goes by the way, known before it is taken ("Parcel to Dieter in Ritterburg: 70 gold"):

  | Way | Coach, one way | Pay |
  |---|---|---|
  | Laumkiemis and Kernavė | 20 to 30 | 50 |
  | Kernavė and Medvėgalis, Ritterburg or Belozersk | 40 | 70 |
  | any two others, over Kernavė | 60 to 80 | 95 |

  One parcel hardly pays its ride. Several at once, or one on the party's way, do: it rewards planning.
* **Experience**: 50, 70 or 100 each, by the same three ways.
* **No reputation**, as the bounties: it would run up without end.
* **The parcel** is a quest item that takes room in the pack (2 x 2 cells): not sold, dropped or opened. No room, not taken.
* **Time**: 30 days. Later the receiver pays half; it never fails, so no dead parcel stays in a pack. A giver whose parcel is still on its way has no new one.
* **Tongues**: to take one the party needs a shared tongue with the giver, as for every quest. To hand it over it needs none: the name is on the parcel.
* **The notes**: each parcel among the current quests, with the receiver, town and days left ("Parcel for Dieter in Ritterburg: 12 days", then "late, half pay"); "Parcels delivered: 4, 265 gold"
  beside the bounties' sum. The parcel's info box names its receiver too.

## Plan

* Built as plan [monthly-bounties](solved/monthly-bounties.feature.md) is (`src/rules/bounties.*`): `src/rules/parcels.*`, a table `content/tables/parcels.tsv` (region, giver, item) and the list
  of receivers, the talk files' `parcel REGION offer|waiting|done` blocks. Use the month count, the random stream and the notes' lines the bounties have; share, do not copy.
* One short "received" line a receiver, and one for a late parcel.
* The receiver's tile shows without a shared tongue, where the other tiles do not (`src/rules/talk_options.*`).
* Five quest items with pictures (`content/tables/items/quest.tsv`).
* The save: a region's month, receiver, day taken, state; the count and the sum. A new tag, empty for old saves; a fixture ([development.md](../development.md#save-games)).
* A check at the start: every giver and receiver exists and has a shop, each region one giver, every two towns a pay below 100.
* Unit tests: one a month, the draw (towns not visited left out, Kernavė always in, never its own town), the three pays, half after 30 days, no second while one is on its way, no room, two
  parcels for one receiver, without a tongue, the save and an old save.
* Docs: design/quests.md (after The month's bounties), glossary.md, where-is-x.md, testing.md.

## Later, not here

* The hamlets of plan [foot-hamlets](map.foot-hamlets.feature.draft.opus.md) as rare receivers: 95 gold, on foot only.

## Play-test

* `tests/play/monthly-courier.txt`, before Tautvydas' door, a new party with the coach's fare: his tile names the town and the gold. Take it: the parcel is in the pack, the notes name it.
* Ride to Kernavė and hand it over: 50 gold. Is it worth doing on the way, and dull as a living?
* Go back in the same month: he has none. In the next month: a new one.
