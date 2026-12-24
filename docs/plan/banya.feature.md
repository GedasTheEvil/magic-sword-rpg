# The bathhouse: rest and healing for gold

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [slavic-town](solved/slavic-town.feature.md), [pirtis](solved/pirtis.feature.md) first.

## Idea

Split from [slavic-town](solved/slavic-town.feature.md) (2026-12-20). The user, 2026-12-19: a bathhouse (banya) in Belozersk: rest and
healing for gold, our own service.

The user, 2026-12-22: the banya is the Slavic bathhouse; the Baltic one is the pirtis (Lithuanian; Latvian: pirts). So
"banya" is the name in Belozersk only. Kernavė and Medvėgalis get a pirtis each (the user, the same day): plan
[pirtis](solved/pirtis.feature.md), which comes first and builds the service's rules; this plan adds the banya's model, keeper and
data.

## Plan

* A bathhouse model (Blender 5: a small log house with a stove chimney, by the river; not the pirtis's
  model, which has no chimney) and its building screen.
* The service: a steam bath for gold: the party rests (time passes as a short rest) and heals (health; which
  conditions: as the pirtis), a price in `buildings.tsv`; the rules are plan pirtis's.
* A keeper (`npcs.tsv`, talk file). Unit tests: the service (gold, time, healing).

## Built (the agent's choices)

* On the bank between the landing and the lake, its porch to the town, a path from the landing's road, a pier behind it.
* 15 gold, as Kernavė's pirtis; the same two hours, health and weakness (`buildings.tsv` `steam`, no new rule).
* The keeper: Bratila, the banshchik, a red-faced man of about 50, who speaks only Slavic; the bath needs no shared tongue.
* The house: bright logs, a white carved gable on blue, green whisks on the porch's beam, a whitewashed chimney with smoke
  (a new `fire` kind, `chimney`: a narrow plume, no light).

## Play-test

* `bin/game --play tests/play/banya.txt`: the banya before the river, a hurt party that knows Slavic; Space at the door.
* Belozersk: hurt, take a steam bath: gold taken, time passed, health back.
