# Medvėgalis, a pagan hill-fort town: the Baltic stop of the duke's errand

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-19, size M, needs [kernave-city](kernave-city.feature.md) first.

## Idea

The user, 2026-12-19: the duke's errand (plan [dukes-errand](../dukes-errand.feature.draft.opus.md)) sends the party to one pagan, one Order and
one Slavic place. This is the pagan one: a Baltic chief, a peer of the duke and proud of it, holding the old ways
more strictly than Kernavė (no church here). This plan makes the region and the town.

Split on 2026-12-20 (the user: no draft above M) from the first pagan-town draft into: pagan-town, [pagan-chief](../pagan-chief.feature.draft.opus.md), [pagan-shops](../pagan-shops.feature.draft.sonet.md).

## Plan

* Name (the user, 2026-12-19): **Medvėgalis**, a real hill fort of the western Balts. West of Kernavė
  (`edge west medvegalis 7` there, `edge east kernave 7` here; days: plan [coach](../coach.feature.draft.opus.md), were 3), the Order's lands by the
  sea beyond it (game-lore.md The world).
* The region (`tools/map/region_gen.py` once, then terrain.py): a great hill fort on a steep hill above a village of
  log houses; a sacred grove with an eternal fire (the fire altar decor); fields, forest, a bog. Faction `baltic`
  (plan reputation). Existing Baltic models only, by `tools/map/decor.py`. Room on the fort for the chief's hall and
  the sanctuary (plan pagan-chief).
* `bin/mapcheck` clean; the loading screen names it.

## Done

* Medvėgalis (`content/maps/regions/medvegalis/`): region_gen once, then a one-off script on terrain.py's grids and
  decor.py (its steps in region.map's head). `title Medvėgalis`, `edge east kernave 7`; Kernavė got
  `edge west medvegalis 7` on its west road. The world map already showed it.
* The fort: a hill with 49 degree sides, its top 48 m over the village (the duke's hill: 26), ringed by a palisade with
  a gate tower and two towers; half-way up a bailey (stable, houses, granary) in its own palisade. A ramp from the
  green to the bailey's gate (16 degrees), then a ledge along the south flank under the wall to the top (19 degrees).
* The village round its green: 14 yards with kitchen gardens, a farmstead south, a tavern, a smithy and two shingled
  houses for plan pagan-shops, the sweep well, a smock mill, a cattle pen, field strips. No doors yet.
* The sacred grove on a knoll north-east: the eternal fire (`altar`) in a ring of standing stones under old oaks. The
  bog south-west: pools, reeds, dead trees. Forest north and south. Farm animals, dogs, birds; no monsters, no forage.
* Room for plan pagan-chief: the middle of the fort's top (13 m round 186,183, a dirt yard south of it) for the hall,
  the glade behind the fire (12 m round 394,164) for the sanctuary.
* `faction baltic` stands in the header (the format reads it); nothing uses it until plan reputation.
* The implementer's choices: `wake pagirys`, as Kernavė; the road goes on to the west edge without a neighbour (the
  Order's lands later); Kernavė's river bed raised at its west edge, where an arrival stood too deep (mapcheck).
* Unit test (region_test.cpp); scenarios `pagan-town` (there and back, the days), `-village`, `-fort`, `-grove`, `-bog`.

## Play-test

`bin/game --play tests/play/pagan-town.txt`

* On Kernavė's west road walk west over the edge: the travel prompt says Medvėgalis, 7 days; the clock moves; the
  loading screen names it. Medvėgalis: the fort on its hill beyond the fields and the village.
* From the green take the ramp up to the bailey, then the road under the wall to the gate tower and the fort's top.
* The lane north-east to the grove: the eternal fire among stones and old oaks; the bog south-west of the fort.
* Back east over the edge: Kernavė, 7 days.
