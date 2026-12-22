# The coach: stables ride between regions

Status: draft 2026-12-20, size M, prio medium, needs [kernave-city](solved/kernave-city.feature.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: the stable has a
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

## Play-test

* At Laumkiemis' stable take the coach to Kernavė: 30 gold, 1 day on the clock, no food eaten, the party at Kernavė's stable; and back.
* Walk there over the edge: the prompt names 5 days and the food; the food is gone on arrival. Short of it: they arrive weak.
