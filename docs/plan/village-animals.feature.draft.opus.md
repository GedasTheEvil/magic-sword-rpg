# Village animals and wildlife

Status: draft 2026-12-14, size L, needs nothing first.

## Idea

Animals make the village and its fields feel alive. Farm animals stay near the village: chickens, cows, goats and
dogs. Wild birds roam wider: crows and sparrows.

## Plan

* New procedural Blender models with idle and walk clips ([modeling.md](../modeling.md)): chicken, cow, goat, dog,
  crow, sparrow. Birds also get a fly clip.
* Farm animals wander a home area on the region map (a pen, a yard, a field), the way peaceful monsters wander
  (plan monster-combat). They never notice or chase the party.
* Birds peck on the ground, fly off when the party comes close, and land again further away.
* Open points (the implementer decides, or asks the user): can the party attack animals, and what happens then
  (loot, the villagers' reaction); do dogs follow or bark at the party; animal sounds; how many of each, and where.
* Unit tests for the rules (home-area wander, bird flee distance); `bin/mapcheck` stays clean.

## Play-test

* `bin/game --play tests/play/village-animals.txt`: chickens, cows, goats and dogs move around the village and stay
  near their home areas.
* Walk towards crows or sparrows on the ground: they fly off and land further away.
