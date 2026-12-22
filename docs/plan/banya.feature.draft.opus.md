# The bathhouse: rest and healing for gold

Status: draft 2026-12-20, size M, needs [slavic-town](slavic-town.feature.draft.opus.md), [pirtis](pirtis.feature.draft.opus.md) first.

## Idea

Split from [slavic-town](slavic-town.feature.draft.opus.md) (2026-12-20). The user, 2026-12-19: a bathhouse (banya) in Belozersk: rest and
healing for gold, our own service.

The user, 2026-12-22: the banya is the Slavic bathhouse; the Baltic one is the pirtis (Lithuanian; Latvian: pirts). So
"banya" is the name in Belozersk only. The Baltic town gets a pirtis of its own (the user, the same day): plan
[pirtis](pirtis.feature.draft.opus.md), which comes first and builds the service's rules; this plan adds the banya's model, keeper and
data.

## Plan

* A bathhouse model (Blender 5: a small log house with a stove chimney, by the river; not the pirtis's
  model, which has no chimney) and its building screen.
* The service: a steam bath for gold: the party rests (time passes as a short rest) and heals (health; which
  conditions: as the pirtis), a price in `buildings.tsv`; the rules are plan pirtis's.
* A keeper (`npcs.tsv`, talk file). Unit tests: the service (gold, time, healing).

## Play-test

* Belozersk: hurt, take a steam bath: gold taken, time passed, health back.
