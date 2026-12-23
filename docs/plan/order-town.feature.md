# Ritterburg, an Order town: the Christian stop of the duke's errand

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-19, size M, needs [order-castle](solved/order-castle.feature.md), [stone-church](solved/stone-church.feature.md), [kernave-city](solved/kernave-city.feature.md), [peoples-houses](solved/peoples-houses.feature.md) first.

## Idea

The user, 2026-12-19: the Christian stop of the duke's errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)). The Order's commander
is a peer of the duke, not his vassal: the letter is diplomacy between rivals. The tongue matters here (the user,
2026-12-19): knights, monks and townsfolk speak Germanic, the clergy Latin
([game-lore.md](../game-lore.md#tongues-and-letters)); the conquered Baltic villagers outside the walls still speak
Baltic. This plan makes the region and places the town.

Split on 2026-12-20 (the user: no draft above M) from the first order-town draft into: order-town, [order-castle](solved/order-castle.feature.md), [stone-church](solved/stone-church.feature.md), [order-commander](order-commander.feature.draft.opus.md), [order-shops](order-shops.feature.draft.sonet.md).

## Plan

* Name (the user, 2026-12-19): **Ritterburg** (Kreuzwald was the other choice). North of Kernavė
  (`edge north ritterburg 7` there, `edge south kernave 7` here; the Order holds lands north and west, game-lore.md
  The world). A stable with a coach: from Kernavė 20 gold a day (design.md, Walking and the coach), 2 days (the agent's); its own coach rests on Sunday (the user, 2026-12-22; plan [coach-schedules](solved/coach-schedules.feature.md)).
* The region (`tools/map/region_gen.py` once, then terrain.py): the Order's castle (plan order-castle), a walled
  town beside it (Germanic houses from plan peoples-houses; a post mill outside), the stone church (plan
  stone-church), a Baltic village outside the walls (existing Baltic models). Faction `germanic` (plan reputation).
* `bin/mapcheck` clean; the loading screen names it.

## Done

* Ritterburg (`content/maps/regions/ritterburg/`): region_gen once, then a one-off script on terrain.py's grids and decor.py
  (its steps in region.map's head). `title Ritterburg`, `faction germanic`, `wake pagirys`, `edge south kernave 7`; Kernavė got
  `edge north ritterburg 7` and a road from the Germanic lane's end over a ford in the Šventupė through the wood.
* The town (the layout is the agent's choice): a rectangle of the castle's brick wall, 125 x 109 m, corner towers, three gates
  (south from Kernavė, north to the castle, east to the village); a straight main street, the market square with the stone
  church, a street to the east gate, a lane under the west wall; 30 timber-framed houses, the tithe barn, gardens.
* The houses in three limewashes: `timber_frame_house_ochre`, `_red` (`tools/textures/house_colours.py`), the same model; a
  texture without a normal map of its own takes its model's (world_scene.cpp).
* The castle (set `order_castle`) on a rise 7.5 m over the town and 18 m over a lake. The Baltic village outside the east
  gate: seven yards, a well, on the green the stump of its felled oak. The post mill south-west; field strips, woods.
* The stable inside the south gate: from Kernavė on weekdays 3 and 6 (one taken from Pagirys, one from Medvėgalis), back on
  2, 4 and 6; 2 days, 40 gold; none on the seventh day.
* No people and no doors but the stable's: plans [order-commander](order-commander.feature.draft.opus.md),
  [order-shops](order-shops.feature.draft.sonet.md); the places kept for them stand in region.map's head.
* Unit tests `order_town_test.cpp` (the ways there and back, the ford, walks through every gate); scenarios `order-town`,
  `-coach`, `-gate`.

## Play-test

`bin/game --play tests/play/order-town.txt`

* Walk north from Kernavė over the edge: the prompt says Ritterburg, 7 days (plan [coach](solved/coach.feature.md)); the
  loading screen names it; the road leads to the town's south gate.
* `bin/game --play tests/play/order-town.town.txt`: up the main street, the square and the church, through the north gate up
  to the castle's yard; out of the east gate to the Baltic village; the post mill south-west.
* The stable inside the south gate: the coach to Kernavė (weekdays 2, 4, 6).
