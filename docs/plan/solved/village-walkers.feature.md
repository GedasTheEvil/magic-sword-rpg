# Village walkers: villagers out in the streets

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size L, needs [village-npcs](../village-npcs.feature.md) first.

## Idea

MM's street NPCs: villagers walking the outdoor village, between its houses, the well and the fields. Walk up to one,
press F (or click), and a talk box shows their portrait, name and a line or two of talk. They make the village feel
lived in. The people inside the buildings are plan village-npcs; this plan reuses its NPC table, portraits and topic
files for the people outside.

## Plan

* Walkers in the NPC table (`npcs.tsv`, from village-npcs), with a model and a home area on the map instead of a
  building.
* Models: MPFB humans built like the party's in character creation (`tools/blender/models/doll_body.py`, its
  `MACROS` presets: age, sex, build per person), rigged with a walk and an idle clip, exported in the engine's
  format ([modeling.md](../../modeling.md)); their portraits from the same body (`portrait_bust.py`). Not the
  dungeon-crawl characters (they do not fit the world). Clothes: plain villagers' linen and wool; the men in white
  linen shirts ([design.md](../../design.md#setting), Clothing).
* Assets: MPFB's installed CC0 packs ([modeling.md](../../modeling.md), MPFB2) give skins, eyes, eyebrows, hair, beards,
  shoes, skirts and dresses; their shirts and pants are modern (t-shirts, jeans), so the linen shirt, trousers and
  wraps are scripted (as the doll's clothes, `cloth_region`) or reshaped from a pack mesh. Low-poly proxies and few
  vertices: many walkers on screen. Exported as skinned `.glb` (plan skeletal-models; the user, 2026-12-14: no MD3
  for the villagers): one file a villager with its walk and idle, at most 64 joints (MPFB's 163 bones folded to the
  36 the clips move, `gltf_export.fold_bones`).
* Walk and idle clips: keyframed on the MPFB rig in Python (as `humanoid_player.py`'s clips), the implementer's
  choice; if that walk looks stiff, CMU motion capture (BVH, free, Blender's built-in importer) retargeted to the
  MPFB rig is the fallback (ask the user before downloading the data or a retarget add-on).
* Placed in the map's text (like monsters): id, start point, wander radius or a short path of points.
* Movement: walk the walk animation along their path or to random points in their area, stop and idle a while;
  stay on walkable ground (no water, no steep slopes, no walls), go around houses and each other, never through the
  party (stop and wait). Turn to face the party while talked to.
* Talk: F at one in reach (or a click) opens a small talk box (the building screen's dialog look, `ui_draw.h`):
  portrait, name, greeting, their topics. Generic villagers can share a pool of random lines (local news, weather,
  the rats, the bats); a named one has their own topics.
* A few walkers (proposal 4 to 6): a child, a farmer, an old man, a woman with a basket; names Lithuanian in sound.
* Right-click info on a walker: none (round 1): a villager is a monster, plan monster-info shows it.
* Attacked (round 1, design.md Combat: whatever walks outside can be killed): Q with a walker the nearest in view
  turns all the region's walkers into monsters (monsters.tsv `villager` with each one's name, model, size), hostile,
  remembered per map for the session; clips `att` and `die`. Tests: monsters_test (join), walkers_test (Q's target),
  scenario `village-walkers-attack`.
* Unit tests: the placement parse, the wander rule (stays in its area, on walkable ground), the reach check for
  talking.
* Not here: day and night schedules (plan time-of-day can add: home at night), walkers in combat or fleeing monsters
  (plan monster-combat), hiring.

## Play-test

`bin/game --play tests/play/village-walkers.txt` (the south lane, looking into the yard).

* Walkers move about the yard and the lanes and stop now and then; the walk looks natural (no sliding feet). None
  walks through a house, into water or through the party (stand in one's way: they wait).
* F (or Space, or a click) at a walker in reach: the talk box with their face, name and words; they turn to the party.
* The farmer goes west along the road to his fields and back; Mingailė (with a basket) east towards the grove.
* Round 1: right-click on a walker: no tooltip (it looks around). Q at a walker: every walker turns on the party and
  fights (arm raised, struck down); killed, one falls on its back and lies as a corpse (Space loots it). Leave the
  village and come back: they are still hostile, the dead still lie.

## Play-test feedback

### Round 1 (2026-12-14)

- [x] villagers can not be attacked, and they must be: attacking one turns all of them hostile (design rule: whatever walks outside can be killed, no exceptions)
- [x] the right-click tooltip on a villager must go (a later plan shows the monster info screen for every monster, villagers too)
