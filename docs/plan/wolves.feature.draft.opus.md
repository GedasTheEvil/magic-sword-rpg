# Wolves: the first monster of this world's forests

Status: draft 2026-12-20, size M, needs [animal-models](animal-models.feature.draft.opus.md) first.

## Idea

Found 2026-12-20: beyond rats, bats and farm animals there is no monster of this world. The lore's first is the wolf,
the forest's hunter ([game-lore.md](../game-lore.md#creatures)), then the vilkolakis (a later plan).

## Plan

* A wolf model (Blender 5, a skinned `.glb`, [skeletal models](../modeling.md#skeletal-models)): clips walk, run,
  idle, `att` (a bite, a lunge), die; a hurt clip if cheap.
* `monsters.tsv` a family of three (MM's): wolf, grey wolf (bigger, darker), the pack's leader (a tint, larger). Pack
  behaviour (the monsters near it join, as now); fast, weak alone. Their sound (a growl, a howl when it notices the
  party), [nature-ambience](nature-ambience.feature.draft.opus.md) may add the howl at night.
* Placed in Pagirys's deep forest by `monster` lines, away from the village and the early paths; a pack near the
  bog. `bin/mapcheck` clean.
* Corpse: a little gold or none (wolves carry nothing); a pelt with plan monster-loot.

## Play-test

* Pagirys, a play script at the forest's edge: a pack notices the party, closes fast, the leader with them.
