# The fort's temple by the path: a church or a temple of the old gods, the Missionary's third promotion

Status: draft 2026-12-20, size L, needs [fort-church](solved/fort-church.feature.md), [path-choice](solved/path-choice.feature.md), [path-envoys](events.path-envoys.feature.draft.opus.md) first.

## Idea

The user, 2026-12-20, 2026-12-23 and 2026-12-28 (refined). After the oath the bare church at the party's fort (plan
[fort-church](solved/fort-church.feature.md)) is completed by the path: one stone building, two looks. It is the quest of the Missionary's third
promotion. Three pieces on either path, brought in any order (goal `pieces`), each paying its share of the experience, the promotion with the last:
17 000 each for everyone, 27 000 more for the Missionary with the last (the user, 2027-01-02; plan [third-promotions](mechanics.third-promotions.feature.draft.opus.md)).

## Rule

| | Christian path | Pagan path |
|---|---|---|
| Giver | the archbishop of Ritterburg, a new person in its stone church | the krivis Almantas in Medvėgalis |
| The heart | **the bell**, mended: he hands it over, a big thing to carry | **the eternal fire** from Medvėgalis' grove, in a pot; it must not die on the way |
| The dress | **decorations**: an altar cloth, candlesticks, a cross | **sacred plants**: oak, rue, linden |
| Who serves | **Brother Anno**, the monk of Ritterburg | **Mintautas**, the vaidila of Medvėgalis' grove |
| The Cleric becomes | Inquisitor | Vaidila / Vaidilutė |

* The one who serves follows the party (`follow`, `stays`) and is the building's keeper from then on.
* **The fire** (the numbers the agent's): the pot of embers lasts the longest way on foot from Medvėgalis to Vilkakalnis and 3 days more, counted from
  when it is filled. Dead, it is a pot of ash: Almantas fills it again, for nothing but the way back. He says so when he gives it.
* **The decorations** (the agent's): the cloth from a weaver, the candlesticks from a smith, the cross from Ritterburg's church; bought, about
  500 gold together. **The plants**: an oak sapling, rue and a linden sapling, from the herb women and the woods.
* The Pagan path takes over what the Order paid for: the betrayal in stone ([game-lore.md](../game-lore.md#the-path-and-betrayal)). Almantas knows it and says it.
* Done, the building is the fort's temple: healing, curing, donations (as plan church-temple's), for the faction of the path. Raising the dead: later.
* A party without a Cleric gets the honorary award ("Honorary Inquisitor" / "Honorary Vaidila"). It cannot burn, as the bare church.
* No second hiring of craftsmen (the user, 2026-12-28): it would repeat plan fort-church.

## Plan

* Offered only on the giver's own path: the gate described in plan [third-promotions](mechanics.third-promotions.feature.draft.opus.md); whichever plan comes
  first builds it. `needs` the quest of plan fort-church. `promote missionary_cleric path`.
* Two looks of fort-church's model, a row each in plot_buildings.tsv: the plot `church` must take the dressed one in place of the bare one (a `fixed`
  plot takes one building today).
  * Church: the bell in its gable, a cross on the roof, crosses round it.
  * Temple: Baltic signs, the fire inside and the old `fire_bowl` beside it lit, the oak, the rue and the linden planted round it.
* A new goal piece, a follower brought to a place, unless plan fort-church has it. Items: the mended bell (as `broken_bell`, 7 x 8 cells), the pot
  (as `fire_pot`), the decorations, the plants.
* The dress shows when the party comes back or has let time pass (design.md, Plots and stages).
* Anno and Mintautas gone from their old places (Mintautas' goat too): the talks of others that name them are checked.
* Tests: each path's quest not offered on the other; the pieces in any order; the fire dead a day late, filled again; both looks; the services; the
  promotion and the honorary award. Docs: design.md (Party, Quests), game-lore.md.

## Play-test

* Two scripts, one a path, at Vilkakalnis with everything in the packs and the servant following: hand it over, rest, look at the building, be healed in it.
* A third in Medvėgalis: fill the pot and carry the fire home on foot. Is the time fair?
