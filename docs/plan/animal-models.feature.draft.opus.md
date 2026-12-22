# Animal models from a ready-made set: a trial with the wolf and the cow

Status: draft 2026-12-22, size M, needs nothing first.

## Idea

The user, 2026-12-22: people got better once they came from a ready-made base (MPFB); wild and farm animals, modelled
procedurally today, could gain the same way. There is no MPFB for animals (searched 2026-12-22: no mature generator with
presets), so the base is a ready-made set of rigged models. Whether it looks good enough beside our people is the
question: a trial with two animals first, the user judges it.

## Sources

* **Quaternius, Ultimate Animated Animals** (https://quaternius.com/packs/ultimateanimatedanimals.html; CC0; FBX, OBJ,
  glTF, .blend; rigged, clips such as idle, walk, gallop, attack, death): alpaca, bull, cow, deer, donkey, fox, two
  horses, husky, shiba, stag, wolf. The user allowed its download for this plan (2026-12-22); no other pack without
  asking. Check the licence file in the download; keep the source out of `media/`, as the MPFB packs.
* **Rigify** (ships with Blender; quadruped, wolf, horse and cat skeletons): the rig, if a mesh without one is used.
* Gaps (goat, hen, boar, bear): single CC0 or CC-BY models, each licence checked, its author in `content/credits.txt`;
  ask the user before a download.
* Not used: NC licences; SMAL (believed to be for research only); models of unclear origin.
* Folklore creatures are not in this plan: human-shaped ones come from MPFB.

## Plan

* The wolf and the cow from the set: smoothed and reshaped to natural proportions, our own fur texture (procedural,
  baked, as our other models), the look of the MPFB people beside them, not flat colours. A script does it
  (`tools/blender/models/`), repeatable from the downloaded files.
* Exported as skinned `.glb` with our clip names ([skeletal models](../modeling.md#skeletal-models)); timing and size as
  `monsters.tsv` wants. Triangles: about what a villager has, or fewer.
* The trial replaces nothing: today's cow stays, the new models get rows of their own on a test map.
* Shots for the user: the new cow beside today's cow and a villager, the wolf beside a villager, by day, near and at
  10 m, standing and mid-walk.
* The verdict decides the next drafts: good, the [wolves](wolves.feature.draft.opus.md) plan uses this wolf, and a
  draft replaces the farm animals; not good, a better single mesh on a Rigify skeleton. Write it here.
* modeling.md: how an animal is made from the set.

## Play-test

* `bin/game --play tests/play/animal-models.txt` (a test map): today's cow, the new cow, the wolf and a villager side by
  side. Walk round them: do the new ones fit the people and the world better than today's cow?
* The wolf attacks: walk, run, bite and death look natural.
