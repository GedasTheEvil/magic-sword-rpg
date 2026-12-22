# Medvėgalis, a pagan hill-fort town: the Baltic stop of the duke's errand

Status: draft 2026-12-19, size M, needs [kernave-city](solved/kernave-city.feature.md) first.

## Idea

The user, 2026-12-19: the duke's errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)) sends the party to one pagan, one Order and
one Slavic place. This is the pagan one: a Baltic chief, a peer of the duke and proud of it, holding the old ways
more strictly than Kernavė (no church here). This plan makes the region and the town.

Split on 2026-12-20 (the user: no draft above M) from the first pagan-town draft into: pagan-town, [pagan-chief](pagan-chief.feature.draft.opus.md), [pagan-shops](pagan-shops.feature.draft.sonet.md).

## Plan

* Name (the user, 2026-12-19): **Medvėgalis**, a real hill fort of the western Balts. West of Kernavė
  (`edge west medvegalis 7` there, `edge east kernave 7` here; days: plan [coach](coach.feature.draft.opus.md), were 3), the Order's lands by the
  sea beyond it (game-lore.md The world).
* The region (`tools/map/region_gen.py` once, then terrain.py): a great hill fort on a steep hill above a village of
  log houses; a sacred grove with an eternal fire (the fire altar decor); fields, forest, a bog. Faction `baltic`
  (plan reputation). Existing Baltic models only, by `tools/map/decor.py`. Room on the fort for the chief's hall and
  the sanctuary (plan pagan-chief).
* `bin/mapcheck` clean; the loading screen names it.

## Play-test

* Travel west from Kernavė: 7 days; Medvėgalis: the fort on its hill, the village, the grove's fire.
