# Kernavė, the duke's city: the second region, north of Pagirys, and its Baltic district

Status: draft 2026-12-19, size M, needs nothing first.

## Idea

The user, 2026-12-19: the duke's city lies north of Pagirys, a trip from Laumkiemis; its name is **Kernavė** (the
real older capital of the Baltic lands, a city under hill forts: real names are allowed, game-lore.md). The main
quest is here ([game-lore.md](../game-lore.md#the-invitation)): the party brings the duke's letter, and he sends it
on his errand (plans [duke-castle](duke-castle.feature.draft.opus.md), [kernave-duke](kernave-duke.feature.draft.opus.md), [dukes-errand](dukes-errand.feature.draft.opus.md)).
Neutral ground on both paths: the oak and the cross stand side by side.

The user, 2026-12-20: the duke's invitation has already drawn pagans, Germans and Slavs; each people settled its own
district round the shared market square. This plan makes the region and the Baltic district; the others come with
plan kernave-districts.

Split on 2026-12-20 (the user: no draft above M) from the first kernave-city draft into: kernave-city (the
region and its Baltic district), [kernave-duke](kernave-duke.feature.draft.opus.md),
[kernave-shops](kernave-shops.feature.draft.sonet.md), [peoples-houses](peoples-houses.feature.draft.opus.md),
[kernave-districts](kernave-districts.feature.draft.opus.md), [church-temple](church-temple.feature.draft.opus.md),
[coach](coach.feature.draft.opus.md), [guild-houses](guild-houses.feature.draft.opus.md),
[kernave-guilds](kernave-guilds.feature.draft.opus.md), [self-runes](self-runes.feature.draft.opus.md).

## Plan

* Pagirys gets `edge north kernave 2` (2 travel days; the user, 2026-12-19) and a road from the village to the north
  edge (the river road along the Juodupis: `tools/map/terrain.py paint`, never region_gen again). Kernavė gets
  `edge south pagirys 2`. The travel itself exists (region edges, the travel prompt, the days on the clock).
* The region: first draft by `tools/map/region_gen.py kernave` once, then terrain.py. Layout (the user, 2026-12-19,
  after the real place): a wide river valley (the Neris-like river, our own name: Šventupė) with a row of steep hill
  forts on its bank; the highest left for the duke's hall (a timber castle in a palisade, a ramp road up: plan
  duke-castle builds it, this plan shapes the hill and the ramp). The town in the valley at their foot: a market
  square in the middle, the gate and palisade where the river road enters from the south. The town in the end:
  20 to 30 houses.
* The Baltic district (the biggest, under the hill forts): log houses, granaries, a smock mill, the sacred oak with a
  fire altar on the square's side (the church comes opposite it with plan kernave-districts: freedom of faith,
  seen), by `tools/map/decor.py place`, existing models only. Room left round the square for the Germanic and the
  Slavic district, for a temple of the old gods by the oak (plan church-temple) and for the stable by the gate (plan
  coach). Houses without a use yet get no door, or a plain house screen as in Laumkiemis.
* `bin/mapcheck`: no error, no warning; the loading screen names it.
* The map screen and cartography: Kernavė is a region like Pagirys (explored per region).

## Play-test

* Walk north from Laumkiemis on the river road to the edge: the travel prompt says Kernavė, 2 days; the clock moves.
* Kernavė: the gate, the valley, the hill forts along the Šventupė, the Baltic district and the oak by the square;
  walk back south to Pagirys.
