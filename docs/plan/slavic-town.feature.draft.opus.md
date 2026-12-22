# Belozersk, a Slavic prince's town: the Slavic stop of the duke's errand

Status: draft 2026-12-19, size M, needs [slavic-kremlin](slavic-kremlin.feature.draft.opus.md), [kernave-city](solved/kernave-city.feature.md), [peoples-houses](solved/peoples-houses.feature.md) first.

## Idea

The user, 2026-12-19: the Slavic stop of the duke's errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)). A Slavic prince, a peer
and trading partner of the duke, east of the free Baltic lands ([game-lore.md](../game-lore.md#the-world)). This
plan makes the region and places the town.

Split on 2026-12-20 (the user: no draft above M) from the first slavic-town draft into: slavic-town, [slavic-kremlin](slavic-kremlin.feature.draft.opus.md), [slavic-prince](slavic-prince.feature.draft.opus.md), [slavic-shops](slavic-shops.feature.draft.sonet.md), [banya](banya.feature.draft.opus.md).

## Plan

* Name (the user, 2026-12-19): **Belozersk** (Gorodets was the other choice). East or south-east of Pagirys or
  Kernavė (`edge east ...`; 7 days, plan [coach](solved/coach.feature.md), were 3; the user, 2026-12-19; which region: the implementer's choice, with the world
  map's sense). A stable with a coach: from Kernavė 20 gold a day (design.md, Walking and the coach), 2 days (the agent's); its own coach rests on Sunday (the user, 2026-12-22; plan [coach-schedules](coach-schedules.feature.draft.sonet.md)).
* The region (`tools/map/region_gen.py` once, then terrain.py): a river bend, the wooden kremlin on it (plan
  slavic-kremlin), a trading quarter outside its walls (Slavic houses from plan peoples-houses), a post mill
  (design.md Buildings of the peoples). Faction `slavic` (plan reputation).
* `bin/mapcheck` clean; the loading screen names it.

## Play-test

* Travel east: 7 days; the kremlin on the river bend, the trading quarter, the mill.
