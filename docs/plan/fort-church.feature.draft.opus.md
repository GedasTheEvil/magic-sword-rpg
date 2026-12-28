# The fort's church: the Order's investment, the Missionary's promotion to Cleric

Status: draft 2026-12-20, size M, needs [hirelings](solved/hirelings.feature.md), [promotion-quests](solved/promotion-quests.feature.md), [fort-steward](solved/fort-steward.feature.md) first.

## Idea

The user, 2026-12-20, 2026-12-23 and 2026-12-28 (refined; MM6's temple repaired by a carpenter and a stonemason). The second part of the
Missionary's second promotion. The first is built: the broken bell brought to Father Dietmar in Kernavė (`broken_bell`, plan
[promotion-quests](solved/promotion-quests.feature.md)). Now he gives the party an allowance to hire craftsmen, and they raise a church in the
party's own land. It is the Order's investment, which is why the Order feels betrayed on the Pagan path
([game-lore.md](../game-lore.md#the-path-and-betrayal)). The church stays bare, with no bell, until the path is chosen: plan
[fort-temple](fort-temple.feature.draft.opus.md) completes it.

## Rule

* **The giver**: Father Dietmar, to every party. Offered once the bell is brought and the village of Vilkakalnis is cleared (plan
  [fort-steward](solved/fort-steward.feature.md), its quest "The village"; the agent's reading of "the party's own land").
* **The allowance**: 1000 gold when the quest is taken (`advance`).
* **The mason**: Eckart in Ritterburg (npcs.tsv, there already), 800 gold. He speaks only Germanic, and so does his offer.
* **The carpenter**, one of two, the party's choice:
  * a plain one, a walker in a town's street, 200 gold: with Eckart exactly the allowance;
  * a master in his house in Medvėgalis, 1000 gold, from the party's own purse. He lives in a house and so cannot die: the quest never locks.
  * What the master gives for the price (the agent's): the church stands in half the days, and his name is in the award's text.
* Both **follow the party** (`follow ID`, `stays ID X Z`; [design/people.md](../design/people.md#hired-help), Quest followers) to the plot `church`. With both
  there the building is ordered; they stay by it until it stands.
* **The promotion** comes when the church stands, not at the bell: the party's Missionaries become Clerics; a party without one gets the award
  "Honorary Cleric". Both awards are in awards.tsv. Told by Dietmar, in Kernavė.
* **It is built of stone, so it cannot burn** (the user, 2026-12-28): the raid passes it by, as the dwelling (plan [fort-raid](fort-raid.feature.draft.opus.md)).

## Plan

* The plot `church` is on the map, 284 312, on the knoll among the stones of the burnt holy place: give it its `fixed`. The cold `fire_bowl` beside it stays.
* A row in plot_buildings.tsv and buildings.tsv, about 20 days (the agent's). Empty inside: no services, no keeper.
* The model: a small stone church (Eckart lays the walls, the carpenter makes the roof and the door), bare, no sign of either faith. Build it so that plan fort-temple can dress it in two ways.
* The quest: a row after `broken_bell` with `needs`, `promote missionary_cleric`. Its goal is new: a building standing on a plot. Check
  whether plan fort-buildings has brought such a goal by then.
* Eckart gone from Ritterburg: his house and his boy Veit stay, Veit's talk knows where he is. He goes home once the church stands.
* A walker's trade is in the role ("a carpenter"; the user, 2026-12-20; glossary).
* Tests: not offered before the village is cleared; the allowance once; each carpenter; the plain one dead, the master still there; no order with
  one craftsman missing; the promotion only once it stands; never burnt. Docs: design.md (Quests, Promotions; Hired help: "no content uses them
  yet" goes), game-lore.md.

## Play-test

* A script in Kernavė with the bell brought, the village cleared: take the quest, hire Eckart in Ritterburg and a carpenter, walk them to the knoll.
* A second at Vilkakalnis, both craftsmen following: the scaffold, a rest until the church stands, bare. Then Dietmar: the Missionary is a Cleric.
