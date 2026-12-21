# The coach: stables ride between regions

Status: draft 2026-12-20, size M, prio medium, needs [kernave-city](solved/kernave-city.feature.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: the stable has a
coach: travel between regions in fewer days, from stable to stable, with no danger on the road, for coin; Laumkiemis
has one too.

## Plan

* A stable in Kernavė (by the gate; the existing `stable` decor) and Laumkiemis' (its `stable` decor by the south
  lane gets a door) sell a ride to the other's stable: fewer days than on foot (1 day, not 2), safe on the road (when
  road dangers come, the coach skips them), for gold (a default of 30 gold the party, tuned at the play-test).
* A building screen with a tile per route ("Coach to Kernavė: 1 day, 30 gold"); the ride takes the gold, moves the
  clock as edge travel does and puts the party at the other stable's door. Routes in the building data
  (`buildings.tsv`, a `coach REGION DAYS GOLD [...]` column; design.md Links), so later towns add theirs.
* Unit tests: a ride (gold, days, arrival), too little gold.

## Play-test

* At Laumkiemis' stable take the coach to Kernavė: 30 gold, 1 day on the clock, the party at Kernavė's stable; and back.
