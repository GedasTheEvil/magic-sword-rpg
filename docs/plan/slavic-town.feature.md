# Belozersk, a Slavic prince's town: the Slavic stop of the duke's errand

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-19, size M, needs [slavic-kremlin](solved/slavic-kremlin.feature.md), [kernave-city](solved/kernave-city.feature.md), [peoples-houses](solved/peoples-houses.feature.md) first.

## Idea

The user, 2026-12-19: the Slavic stop of the duke's errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)). A Slavic prince, a peer
and trading partner of the duke, east of the free Baltic lands ([game-lore.md](../game-lore.md#the-world)). This
plan makes the region and places the town.

Split on 2026-12-20 (the user: no draft above M) from the first slavic-town draft into: slavic-town, [slavic-kremlin](solved/slavic-kremlin.feature.md), [slavic-prince](slavic-prince.feature.draft.opus.md), [slavic-shops](slavic-shops.feature.draft.sonet.md), [banya](banya.feature.draft.opus.md).

## Plan

* Name (the user, 2026-12-19): **Belozersk** (Gorodets was the other choice). East or south-east of Pagirys or
  Kernavė (`edge east ...`; 7 days, plan [coach](solved/coach.feature.md), were 3; the user, 2026-12-19; which region: the implementer's choice, with the world
  map's sense). A stable with a coach: from Kernavė 20 gold a day (design.md, Walking and the coach), 2 days (the agent's); its own coach rests on Sunday (the user, 2026-12-22; plan [coach-schedules](solved/coach-schedules.feature.md)).
* The region (`tools/map/region_gen.py` once, then terrain.py): a river bend, the wooden kremlin on it (plan
  slavic-kremlin), a trading quarter outside its walls (Slavic houses from plan peoples-houses), a post mill
  (design.md Buildings of the peoples). Faction `slavic` (plan reputation).
* `bin/mapcheck` clean; the loading screen names it.

## Built

* The region `content/maps/regions/belozersk/`, faction `slavic`, east of Kernavė (`edge east belozersk 7` there, `edge west
  kernave 7` here): the world map's place, and the coach's road.
* The White Lake (the town's name) west, the river out of the north-east; the kremlin in its bend on a bluff 9 m over the
  water, water north and east, rock under the wall. Its gate looks south, down a ramp to the market square.
* The trading quarter: 26 izbas (sets `slavic_yard` and the new `slavic_yard_granary`) round the square and along four streets,
  porches to the street, no doors yet; the landing with three piers; the post mill on a rise; fields; animals, herbs.
* The stable on the west road: to Kernavė 2 days, 40 gold, days 2, 4, 6. Kernavė's coach here: day 7 (its own towns' coaches
  shift: design.md, Coach schedules). `bin/mapcheck` now refuses a seventh-day ride out of a Slavic or Germanic region.
* Kernavė's river bed is raised within 6 m of its east edge, so that an arrival there can wade out.
* `kremlin_church`: the black gaps in its apse and windows were no holes but faces without a texel of their own; its texture
  is 2048 px now (as the terem's), 10 tiny black triangles left of 121.
* Room left (region.map's head says where): the prince in the terem, shops round the square, the banya between the landing and the
  lake, the Hunter's master in the forest glade over the ford or by the square. No people yet: plan slavic-prince.

## Play-test

* `bin/game --play tests/play/slavic-town.txt`: Kernavė's east road, at its edge. Walk east (W): the prompt says Belozersk, 7
  days; you arrive on the west road, the kremlin far ahead.
* `bin/game --play tests/play/slavic-town.square.txt`: the square. Up the ramp through the gate: the terem, the church; go round
  the church, no black gaps.
* West of the kremlin the street to the landing and its piers; the river round the kremlin's foot; the lake.
* The east street to the mill, then the track: it fords the river to a glade in the forest.
* The stable on the west road (days 2, 4, 6: a coach to Kernavė, 40 gold; else none).
