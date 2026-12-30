# The fort's buildings: plots, common craftsmen, prosperity and taxes

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-29, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs [map-stages](map-stages.feature.md), [fort-steward](fort-steward.feature.md), [tavern-food-days](tavern-food-days.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): home base and management in one. The party picks a building for a plot; that opens a quest to find the craftsman to run it.

## Rule

* **7 free plots for 9 free buildings**, so no fort has everything. Pulling one down frees its plot, no gold back.
* The whole fort costs **over 200 000 gold**: a reason to go into dungeons. The tavern is the cheapest, 6000. The other prices are the agent's:

  | Building | Gold | Days | Gives | Common craftsman |
  |---|---|---|---|---|
  | Dwelling (fixed) | 10000 | 20 | rest, a storage chest, the steward's hall | the engineers |
  | Tavern | 6000 | 15 | food, a room, hirelings, the envoys | a cook: a walker, for hire |
  | Guardhouse | 8000 | 10 | guards who help in the raid | guards, gold |
  | Herbalist | 8000 | 5 | herbs, bottles, potions to expert and 1 master potion a week | gold |
  | Store | 10000 | 10 | goods, the best taxes | gold |
  | Stable | 10000 | 10 | a coach to the towns | gold |
  | Workshop | 12000 | 10 | the next buildings sooner, cheaper repairs | none to find: the engineers move in |
  | Smithy | 15000 | 15 | arms, armour, repair | gold |
  | Training hall | 25000 | 20 | levels up to 20, armsmaster and bodybuilding as new skills (every training yard's; the user, 2026-12-28), no skill ranks | a gift |
  | Magic shop, after the oath only | 40000 | 20 | scrolls or rune sticks, magic items, by the path | none to find: the ally sends the keeper |

  The church is plan [fort-church](fort-church.feature.md)'s. The masters, a price and a favour more: plan
  [fort-masters](../fort-masters.feature.draft.opus.md).
* The workshop, the training hall and the magic shop as above: the user, 2026-12-28. The magic shop's price went up from 25000 (the agent's), since it has no
  master to pay: the whole fort stays over 200 000.
* Three ways to win a craftsman: gold; a thoughtful gift (as the errand's gifts); gold and a favour (the masters).
* **Basic fort**: engineers, dwelling and tavern. It is the turn of the story (plan [saturn-signs](../saturn-signs.feature.draft.opus.md)).
* **Prosperity**: 1 a building, 2 with a master, a burnt one 0. No upkeep, nothing else to watch.
* **Taxes**: 1 % of what the standing buildings cost, each First Day, into the steward's chest, at most 4 weeks' worth, taken in person.
* Food fills up to the tavern's days (plan [tavern-food-days](tavern-food-days.feature.md)).

## Plan

* `content/tables/fort.tsv`: the table above. The steward's page: the plots, what is on each, choose, order, pull down, the chest.
* Splitting it is fine: the basic fort with taxes first, then the seven others.
* Save: tags for the chest and the storage, defaults for old saves. Tests: prices, days, cap, prosperity, burnt, pulled down.
* Models: the storage of looks a people exists ([design/setting.md](../../design/setting.md#buildings-of-the-peoples)); each must fit the plot. Docs: design.md, a section of its own.

* The plots are on the map (plan vilkakalnis-region): `village_west`, `village_road`, `village_north`, `village_east`, `fort_west`, `fort_south`, `fort_east`;
  `dwelling` on the hilltop gets its `fixed` here, with the row in `plot_buildings.tsv`. The steward's tent and its door go once the dwelling is ordered: he must move
  to a place the party can reach from the scaffold's first day on (npcs.tsv `moves` knows one move; plan [fort-steward](fort-steward.feature.md)).

## As built

The whole of it, not split; how it works: [design/fort.md](../../design/fort.md). The agent's choices, open to change:

* The keepers are townspeople the party has met: Burkhard (new, Kernavė), Mingailė, Skomantas, Nomeda, Gleb, Frowin, Lutz, Sirvydas (a fox fur, which his talk hints at).
  Mingailė can no longer be hired as a cook once she keeps the tavern.
* Taxes: the store 2 %, all others 1 %. Repairs in the workshop at half a smith's price; the next buildings in three fourths of their days.
* The coach goes to Laumkiemis, 3 days, 60 gold: Kernavė's stable has no weekday free.
* The steward's tent stands beside the dwelling's plot (`aside`) while it is built.
* The guards come once the captain's quest is done, and stay if the guardhouse goes; they walk the fort; that they help in the raid is plan [fort-raid](../fort-raid.feature.draft.opus.md)'s.

## Play-test

Before the steward's tent, the hilltop cleared, the engineers won, 40000 gold: `bin/game --play tests/play/fort-buildings.txt`

* Go in to the steward, "The buildings": order the tavern on a village plot, then the dwelling: you stand outside, the tent beside its plot.
* The tavern's cook: Mingailė in Laumkiemis (the way there is 5 days), 500 gold. Back at the fort she is in the tavern once it stands.
* Rest until both stand (20 days): the steward is in the house; take the taxes, put things into the storage chest, sleep there.
* Order one more building and pull it down once it stands: the plot is a ruin again.
