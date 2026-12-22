# The coach: stables ride between regions

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs [kernave-city](kernave-city.feature.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: the stable has a
coach: travel between regions in fewer days, from stable to stable, with no danger on the road, for coin; Laumkiemis
has one too.

The user, 2026-12-22: the closest place on foot is **5 days** away; 1 or 2 days only by coach. That is the coach's whole
appeal.

## Plan

* Days on foot: Pagirys - Kernavė 5 (was 2; both `edge` lines). The errand's towns 7 from Kernavė, 2 by coach (the
  agent's numbers: they were 3 on foot against Kernavė's 2). Both change in this plan, together with the coach.
* **Walking costs food, the coach does not** (the user, 2026-12-22). Today travel only moves the clock. Each day on foot
  eats what a rest eats (`restFood`): 5 days are 20 meals for four, 40 gold at Laumkiemis' tavern (2 a meal), against
  the coach's 30 gold and no food. The prompt says it: "Travel to Kernavė? It takes 5 days and 20 food."
* Short of food (the agent's choice): never refused (no dead end); the food goes to 0 and the party arrives weak.
* A stable in Kernavė (by the gate; the existing `stable` decor) and Laumkiemis' (its `stable` decor by the south
  lane gets a door) sell a ride to the other's stable: fewer days than on foot (1 day, not 5), safe on the road (when
  road dangers come, the coach skips them), for gold (a default of 30 gold the party, tuned at the play-test).
* A building screen with a tile per route ("Coach to Kernavė: 1 day, 30 gold"); the ride takes the gold, moves the
  clock as edge travel does and puts the party at the other stable's door. Routes in the building data
  (`buildings.tsv`, a `coach REGION DAYS GOLD [...]` column; design.md Links), so later towns add theirs.
* Unit tests: a ride (gold, days, arrival), too little gold; food eaten on foot, none by coach, a party short of it.

## Done

* Pagirys - Kernavė 5 days on foot, both ways. Kernavė - Medvėgalis (added after this draft) stays 7 on foot; it has no
  coach, whether it needs one is the user's.
* The rules: `src/rules/travel.*` (food on foot, weak when short, the fare, the prompt's words). The routes:
  buildings.tsv's `coach`, `REGION STABLE DAYS GOLD`: the stable is named (the draft had REGION DAYS GOLD), the coach
  stops at that building's door. `bin/mapcheck` wants the region, its door to the stable and a coach back.
* Kernavė's stable stands inside the south gate, west of the river road. No stable keeper to talk to; the tile is on the
  building's own screen (the agent's choice).
* Left out: the errand's other towns (7 on foot, 2 by coach) do not exist yet, their plans say the 7; the coach skipping
  road dangers comes with those dangers.
* Tests: `tests/unit/travel_test.cpp`, scenarios `coach`, `coach-walk`.

## Play-test

* `bin/game --play tests/play/coach.txt`: at Laumkiemis' stable, 100 gold, 12 food. Space, "Coach to Kernavė: 1 day, 30
  gold": the party stands at Kernavė's stable a day later, 70 gold, still 12 food. Turn round, ride back.
* With under 30 gold the tile is grey, its fare red.
* `bin/game --play tests/play/coach.walk.txt`: by Pagirys' north edge with 25 food. Walk north: the prompt says 5 days
  and 20 food; Yes: 5 food left in Kernavė.
* Turn back south: the prompt warns of too little food; Yes: no food, all four weak in Pagirys.
