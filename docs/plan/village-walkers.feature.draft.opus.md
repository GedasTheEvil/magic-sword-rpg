# Village walkers: villagers out in the streets

Status: draft 2026-12-14, size L, needs [village-npcs](village-npcs.feature.draft.opus.md) first.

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
  format ([modeling.md](../modeling.md)); their portraits from the same body (`portrait_bust.py`). Not the
  dungeon-crawl characters (they do not fit the world). Clothes: plain villagers' linen and wool; the men in white
  linen shirts ([design.md](../design.md#setting), Clothing).
* Placed in the map's text (like monsters): id, start point, wander radius or a short path of points.
* Movement: walk the walk animation along their path or to random points in their area, stop and idle a while;
  stay on walkable ground (no water, no steep slopes, no walls), go around houses and each other, never through the
  party (stop and wait). Turn to face the party while talked to.
* Talk: F at one in reach (or a click) opens a small talk box (the building screen's dialog look, `ui_draw.h`):
  portrait, name, greeting, their topics. Generic villagers can share a pool of random lines (local news, weather,
  the rats, the bats); a named one has their own topics.
* A few walkers (proposal 4 to 6): a child, a farmer, an old man, a woman with a basket; names Lithuanian in sound.
* Right-click info on a walker: who they are.
* Unit tests: the placement parse, the wander rule (stays in its area, on walkable ground), the reach check for
  talking.
* Not here: day and night schedules (plan time-of-day can add: home at night), walkers in combat or fleeing monsters
  (plan monster-combat), hiring.

## Play-test

* `bin/game` in the village: walkers move around the street and stop now and then; none walks through a house, into
  water or through the party.
* F at a walker: the talk box with their face and words; they face the party while talking.
