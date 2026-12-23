# The coach between Kernavė and Medvėgalis; Kernavė's fares 20 gold a day

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Idea

Kernavė - Medvėgalis is 7 days on foot with no coach (plan coach left it to the user). The user, 2026-12-22: yes, a
coach, 2 days; every coach from Kernavė costs 20 gold a day, so 2 days are 40 gold.

## Plan

* `buildings.tsv`, Kernavė's stable (`kernave_stable`): two routes, `pagirys laumkiemis_stable 1 20;
  medvegalis medvegalis_stable 2 40`. The ride to Pagirys goes from 30 to 20 gold.
* Medvėgalis gets a stable building, `medvegalis_stable` (name, text in the voice of the other two), its route
  `kernave kernave_stable 2 40` (the way back at the same fare: the agent's default).
* Laumkiemis' ride to Kernavė stays 30 gold: the user's rate is for coaches from Kernavė.
* The place (the agent's default): a second `stable` decor in the village by the road to Kernavė, not the one in the
  fort's bailey (`region.map`, 237.84 224.2), which is the chief's and up a steep ramp. Its door on the road's side, as
  Kernavė's (`door X Z screen medvegalis_stable yaw DEG`), flat ground, clear of the yards, of the houses kept for plan
  pagan-shops and of the grove.
* `bin/mapcheck` wants each region, its door to the stable and a coach back: no error, no warning.
* Tests: `tests/unit/travel_test.cpp` checks one route of 1 day and 30 gold a stable: the shipped routes with their
  own days and fares, both ways, the arrival in front of each door. The scenario `coach` rides from Laumkiemis with 45
  gold and expects the ride back refused: 15 gold is still under 20, so it holds.
* A shot of Medvėgalis' stable and of Kernavė's screen with its two tiles.
* design.md (Walking and the coach): the "not built yet" note goes.

## As built (2026-12-22)

* The stable stands at the east end of the village, south of the road where it comes in from Kernavė (424 330.6), its
  door on the road; the ground was flat enough as it was.
* Kernavė's stable text now names two wagons, one for the south and one for the west.
* Tests: `tests/unit/travel_test.cpp` (all four routes, their days, fares and arrivals), scenario `coach-medvegalis`
  (there and back). Laumkiemis' ride to Kernavė stays 30 gold, the ride back is 20.

## Play-test

* `bin/game --play tests/play/coach-medvegalis.txt`: at Kernavė's stable on a Fourth Day with 100 gold, 12 food. Space:
  one tile, Medvėgalis 2 days, 40 gold. Ride: 2 days later in front of its stable, 60 gold, still 12 food. Turn round:
  Space, the one tile there is Kernavė, ride back for 40.
