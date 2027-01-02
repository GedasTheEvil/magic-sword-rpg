# The fort

Part of the [design](../design.md): the party's fort at Vilkakalnis: its buildings and prices, the keepers, prosperity and taxes,
the steward's page, the storage chest.

Plan [fort-buildings](../plan/solved/fort-buildings.feature.md); the user, 2026-12-26 and 2026-12-28: home base and management in one. The
words, the people picked and the numbers not marked as the user's are the agent's, open to change. The place and its plots:
[places.md](places.md#vilkakalnis); the story: [game-lore.md](../game-lore.md#vilkakalnis); how a plot's building stands: [places.md](places.md#plots-and-stages).

## The way to it

* The village cleared, the steward asks for **the engineers**: Burkhard and his six men, on Kernavė's south street, 2000 gold. Nothing is built without them.
* Then **the dwelling**, and on his list of tiles "The buildings". Whatever the party orders, he names somebody who could keep it: a quest, opened by the order,
  met once the building stands and has its keeper, in either order. No tile offers it before.
* While the dwelling goes up his tent stands beside its plot; once it stands he is in it. If it burns he is back in the tent.

## The buildings

[fort.tsv](../../content/tables/fort.tsv): price, taxes, quest, keeper; the looks and days are plot_buildings.tsv's. Seven free plots for nine free buildings (the user), so no fort has everything.

| Building | Gold | Days | Gives | Its keeper |
|---|---|---|---|---|
| Dwelling (its own plot) | 10000 | 20 | a rest that costs nothing, the storage chest, the steward's hall | the steward |
| Tavern | 6000 | 15 | food to 10 days, a room, a guide and a healer for hire | Mingailė of Laumkiemis, 500 gold |
| Guardhouse | 8000 | 10 | three guards at the gate and in the village | Skomantas of Laumkiemis, 1200 |
| Herbalist | 8000 | 5 | herbs, bottles, potions, 1 master potion a week | Nomeda of Medvėgalis, 800 |
| Store | 10000 | 10 | goods, 2 % taxes | Gleb in Belozersk, 1000 |
| Stable | 10000 | 10 | a coach to Laumkiemis and back, 3 days, 60 gold | Frowin of Ritterburg, 800 |
| Workshop | 12000 | 10 | the next buildings in three fourths of their days, repairs at half a smith's price | the engineers move in |
| Smithy | 15000 | 15 | arms, armour, repair | Lutz of Ritterburg, 1500 |
| Training hall | 25000 | 20 | levels to 20, armsmaster and bodybuilding as new skills | Sirvydas of Medvėgalis, a fox fur |
| Magic shop, after the oath | 40000 | 20 | scrolls or rune sticks, magic items | the ally's: Brother Tilo or Audronė |

* The church is plan [fort-church](../plan/solved/fort-church.feature.md)'s, not on this list. The masters, a price and a favour more, bring the whole fort over 200 000
  gold: plan [fort-masters](../plan/skills.fort-masters.feature.draft.opus.md), after the oath [fort-masters-path](../plan/skills.fort-masters-path.feature.draft.opus.md).
* **Pulling down** frees the plot at once, no gold back, after a question. Not a scaffold, not the dwelling, not the church. A burnt building is pulled down the same way.

## The keepers

* Won in their own talk, by a topic shown once the steward has asked: for gold, or for a gift nobody but they know they want (`price`, `takes ITEM`, `keeps BUILDING NPC` in the
  [talk files](people.md)). They leave their old place for good, whatever stands at the fort, and wait there until their house is ready.
* At the fort each is an `npcs.tsv` row of their own (`fort_cook`), with a talk and a shop of their own, and the face they had.
* A building without its keeper stands empty: no trade, no training, but it counts for the prosperity and the taxes.

## Prosperity and taxes

* **Prosperity** (the user): 1 for each building that stands, the church too; a burnt one and a scaffold 0. With a master 2: plan fort-masters.
* **Taxes** (the user: 1 % of what the standing buildings cost, each First Day): into the steward's chest, at most 4 weeks' worth of what stands, taken in person. The store
  brings 2 % (the agent's reading of "the best taxes"). What is in the chest stays when a building goes. No upkeep.

## The storage chest

In the dwelling, on the steward's tiles: a grid as large as a pack, beside it the pack of the selected character. A click sends a thing across, a drag puts it at a cell or on
a portrait. A thing keeps its enchantment, oil, breakage and potion power there.
