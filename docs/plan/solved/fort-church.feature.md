# The fort's church: the Order's investment, the Missionary's promotion to Cleric

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [hirelings](hirelings.feature.md), [promotion-quests](promotion-quests.feature.md), [fort-steward](fort-steward.feature.md) first.

## Idea

The user, 2026-12-20, 2026-12-23 and 2026-12-28 (refined; MM6's temple repaired by a carpenter and a stonemason). The second part of the
Missionary's second promotion. The first is built: the broken bell brought to Father Dietmar in Kernavė (`broken_bell`, plan
[promotion-quests](promotion-quests.feature.md)). Now he gives the party an allowance to hire craftsmen, and they raise a church in the
party's own land. It is the Order's investment, which is why the Order feels betrayed on the Pagan path
([game-lore.md](../../game-lore.md#the-path-and-betrayal)). The church stays bare, with no bell, until the path is chosen: plan
[fort-temple](../fort-temple.feature.draft.opus.md) completes it.

## Rule

* **The giver**: Father Dietmar, to every party. Offered once the bell is brought and the village of Vilkakalnis is cleared (plan
  [fort-steward](fort-steward.feature.md), its quest "The village"; the agent's reading of "the party's own land").
* **The allowance**: 1000 gold when the quest is taken (`advance`).
* **The mason**: Eckart in Ritterburg (npcs.tsv, there already), 800 gold. He speaks only Germanic, and so does his offer.
* **The carpenter**, one of two, the party's choice:
  * a plain one, a walker in a town's street, 200 gold: with Eckart exactly the allowance;
  * a master in his house in Medvėgalis, 1000 gold, from the party's own purse. He lives in a house and so cannot die: the quest never locks.
  * What the master gives for the price (the agent's): the church stands in half the days, and his name is in the award's text.
* Both **follow the party** (`follow ID`, `stays ID X Z`; [design/people.md](../../design/people.md#hired-help), Quest followers) to the plot `church`. With both
  there the building is ordered; they stay by it until it stands.
* **The promotion** comes when the church stands, not at the bell: the party's Missionaries become Clerics; a party without one gets the award
  "Honorary Cleric". Both awards are in awards.tsv. Told by Dietmar, in Kernavė.
* **It is built of stone, so it cannot burn** (the user, 2026-12-28): the raid passes it by, as the dwelling (plan [fort-raid](../fort-raid.feature.draft.opus.md)).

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

## Built

* Goal `build BUILDING MAP PLOT [by WHO...]` (quests.tsv header; `src/rules/builders.h`): without `by` any building on a plot, for plan
  fort-buildings. The craftsmen follow until both trades are at the plot; Space begins the work, the hint says who is missing.
* 20 days, 10 with Dailius (`dailius:2`). They stand beside the site, then go home. One killed there stays dead; the church stands all the same.
* Eckart moved into his cottage: a person a quest needs is no walker who can be killed. The plain carpenter is Domazhir, in Kernavė's
  Slavic lane (Slavic and Olden). Both craftsmen's tiles show only while the quest wants their trade.
* Talk files: `price GOLD`, `needs away:ID`. plot_buildings.tsv: burnt `never`, a `scaffold` of its own.
* Reward: 6000 experience, no gold, +3 with the Order; the master's name in an award row of his own.
* The model: an empty arch over the gable, `BELL`, `RIDGE`, `SIGN` in `fort_church.py` for plan fort-temple; the inside `church_bare`.

## Play-test

* `fort-church`: Kernavė. Take Dietmar's quest (1000 gold), hire Domazhir in the Slavic lane. Eckart is in Ritterburg, south-east lane; Dailius in Medvėgalis.
* `fort-church.site`: the knoll, Eckart and Dailius with you. Space: the scaffold, both beside it; ten days (a way to Pagirys and back).
* `fort-church.stands`: the same place on the last evening. Rest a night: the church stands, bare. Go in.
* `fort-church.cleric`: Kernavė, the church stands. Tell Dietmar: Bruno is a Cleric.
