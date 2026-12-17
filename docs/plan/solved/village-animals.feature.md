# Village animals and wildlife

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-14, size L, needs nothing first.

## Idea

Animals make the village and its fields feel alive. Farm animals stay near the village: chickens, cows, goats and
dogs. Wild birds roam wider: crows and sparrows.

## Plan

* New procedural Blender models with idle and walk clips ([modeling.md](../../modeling.md)): chicken, cow, goat, dog,
  crow, sparrow. Birds also get a fly clip.
* Farm animals wander a home area on the region map (a pen, a yard, a field), the way peaceful monsters wander
  (plan monster-combat). They never notice or chase the party.
* Birds peck on the ground, fly off when the party comes close, and land again further away.
* Open points (the implementer decides, or asks the user): can the party attack animals, and what happens then
  (loot, the villagers' reaction); do dogs follow or bark at the party; animal sounds; how many of each, and where.
* Unit tests for the rules (home-area wander, bird flee distance); `bin/mapcheck` stays clean.

## Done (2026-12-17)

* Models: `tools/blender/models/farm_animals.py` (cow, goat, dog) and `birds.py` (hen, hooded crow, sparrow), skinned
  `.glb` in `media/models/monsters/animals/` with walk, idle (grazing, pecking), die and the birds' fly clip
  (`ANIMAL_CLIPS`, clip set `animal`). A voxel-remeshed organic skin over the built parts (`organic`, `finish`).
* Rules (`world/monsters.*`): temper `timid` never fights or turns hostile; a hit sends it and its kind that sees it
  fleeing; `shy` metres (column) the party within sight makes it flee (hens 2.5, crows 7, sparrows 4); a farm animal
  goes home after, a bird takes wing (`aloft`, `TAKE_WING`) and lands where it lost the party on open ground. A
  `monster` line's `wander R` sets the home area. Unit tests in `tests/unit/monsters_test.cpp`.
* Placed in Pagirys: cows on the meadow north of the barns, goats south of them, hens and a dog in the yard, a dog
  by the barns, crows on the fields west, sparrows in the yard.
* Open points, decided: animals can be attacked and killed (a little experience, no gold); the villagers do not react
  yet (plan reputation); dogs neither bark nor follow; no animal sounds yet.

## Play-test

* `bin/game --play tests/play/village-animals.txt`: the yard: hens peck and wander, a dog stands about, sparrows
  hop; walk at the hens: they scatter; walk at the sparrows: they fly off and land farther away.
* Turn west and walk to the barns: cows graze on the meadow north of them, goats south; all stay near their spot.
* Walk west past the barns to the fields: hooded crows take wing as you come near and land farther off.
* Hit a hen (Q): it runs off, nothing attacks the party.
