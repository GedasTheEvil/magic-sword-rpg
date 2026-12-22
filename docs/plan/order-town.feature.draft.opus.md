# Ritterburg, an Order town: the Christian stop of the duke's errand

Status: draft 2026-12-19, size M, needs [order-castle](order-castle.feature.draft.opus.md), [stone-church](stone-church.feature.draft.opus.md), [kernave-city](solved/kernave-city.feature.md), [peoples-houses](solved/peoples-houses.feature.md) first.

## Idea

The user, 2026-12-19: the Christian stop of the duke's errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)). The Order's commander
is a peer of the duke, not his vassal: the letter is diplomacy between rivals. The tongue matters here (the user,
2026-12-19): knights, monks and townsfolk speak Germanic, the clergy Latin
([game-lore.md](../game-lore.md#tongues-and-letters)); the conquered Baltic villagers outside the walls still speak
Baltic. This plan makes the region and places the town.

Split on 2026-12-20 (the user: no draft above M) from the first order-town draft into: order-town, [order-castle](order-castle.feature.draft.opus.md), [stone-church](stone-church.feature.draft.opus.md), [order-commander](order-commander.feature.draft.opus.md), [order-shops](order-shops.feature.draft.sonet.md).

## Plan

* Name (the user, 2026-12-19): **Ritterburg** (Kreuzwald was the other choice). North of Kernavė
  (`edge north ritterburg 7` there, `edge south kernave 7` here; the Order holds lands north and west, game-lore.md
  The world). A stable with a coach: from Kernavė 20 gold a day (design.md, Walking and the coach), 2 days (the agent's); its own coach rests on Sunday (the user, 2026-12-22; plan [coach-schedules](coach-schedules.feature.draft.sonet.md)).
* The region (`tools/map/region_gen.py` once, then terrain.py): the Order's castle (plan order-castle), a walled
  town beside it (Germanic houses from plan peoples-houses; a post mill outside), the stone church (plan
  stone-church), a Baltic village outside the walls (existing Baltic models). Faction `germanic` (plan reputation).
* `bin/mapcheck` clean; the loading screen names it.

## Play-test

* Travel north from Kernavė: 7 days (plan [coach](solved/coach.feature.md)); the castle, the town in its walls, the church, the Baltic village outside.
