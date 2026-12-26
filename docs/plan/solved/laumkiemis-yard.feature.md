# Laumkiemis: roads that arrive, whole fences, boats and horses

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs [town-props](town-props.feature.md), [town-horses](town-horses.feature.md) first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: small fixes on the first map a player sees.
Coordinates are X Z in metres.

## Idea

The first village is the fullest one: every house has its people. What looks unfinished:

* The south road, on which the game starts, ends in the grass at 230,345, 15 m before the lake. It comes from nowhere.
* The track from the hill fort ends at 205,248, a few steps before the yard's lane.
* Five stubs of fence, three pieces each, stand alone behind the houses and hold nothing: 240,246; 201,258; 203,307;
  260,303; 267,285.
* The pier (206,361) has no boat, Gaudrimas the fisherman no net outside.
* The stable (246.5,320) stands in grass beside the road, without a horse, a wagon or a path to its door.
* The hill fort's sides are bare grey rock, as Kernavė's.

## Plan

* Paint the road on: 230,345 by 222,353 to the pier at 208,359, so that it is the way to the lake; the fort's track from
  205,248 to the yard's lane at 212,264; a path from the road (232,320) to the stable's door (244,320).
* Each stub grows into a closed kitchen garden (about 8 x 6 m, a dug bed, a gap to the house) or goes. No fence across a
  path the walkers or the rats' quest use.
* Two log boats and a net rack by the pier.
* Two small horses at the stable's rail and the covered wagon beside the door, clear of the start's view up the road; a
  horseshoe sign; signs at the tavern and the smithy.
* A girl beside Linas once plan [medvegalis-fort-life](../medvegalis-fort-life.feature.md) has made `girl_1`; not needed for this plan.
* The hill fort Ąžuolkalnis: turf on its sides, rock only at the outcrop with the bat cave.
* Butrimas says the fort is empty and its palisade rotting; guards stand there since plan fort-guards. One line changed.

## As built

Choices of the implementer (Opus), all in `content/maps/regions/pagirys/` and the tables:

* All five stubs became gardens, 8 x 6 m, a dug bed inside, the 8 and 4 m rail fences of Belozersk (2 m pieces cost about 40 draw calls more), one 2 m piece left out towards the house. The rats' and the walkers' ways are free.
* The lakebed within 9 m of the boats is up to 0.7 m lower, or they would lie on the ground. The shore and the pier are as before.
* The horses and the coach (`horse_harnessed_dun`) stand south of the stable's door: behind the start's back.
* The girl is Eivilė (`girl_1`), Linas' little sister, with two topics.
* The hill fort: turf, 17 small patches of rock where it is steepest, rock at the bat cave and over the fire proving grounds' door.
* Butrimas now counts the garrison: one archer on the wall, one who walks to the well and back.

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, noon, the old map against the new, alternating, the median of 5 runs, other lanes
running (load about 19, so the FPS are low on both sides):

| Spot | FPS | GPU ms | draw calls | triangles |
|---|---|---|---|---|
| the square, all round | 44 / 41 | 23.6 / 24.4 | 1529 / 1621 | 3.24 M / 3.55 M |
| the south road, towards the lake | 49 / 46 | 20.5 / 21.4 | 1306 / 1387 | 2.72 M / 3.02 M |

## Play-test

* `bin/game --play tests/play/laumkiemis-yard.txt` (the start, turned round to the lake).
* A new game: turn round at the start: the road leads down to the lake, to a pier with boats.
* Walk behind every house: no fence stands alone.
* The stable: horses, a wagon, a path to the door. Take the coach to Kernavė.
