# Ąžuolkalnis: a guard on patrol, an archer, a tent, an archery target

Status: draft 2026-12-22, size M, needs [village-guards](village-guards.feature.draft.opus.md) first.

## Idea

The user, 2026-12-22: the hill fort by Laumkiemis (Ąžuolkalnis) is empty. One guard patrols, walking between the fort
and the village well; one archer is stationed in the fort. The fort gets a tent for the guards and an archery target
for practice.

## Plan

* Both are Baltic village guards: the model, clips, talk and `baltic_guard` fight row of plan
  [village-guards](village-guards.feature.draft.opus.md). The archer: the same body with the bow in hand, another face.
* `npcs.tsv` rows (Lithuanian names of our own) and `walker` lines in `content/maps/regions/pagirys/region.map`:
  * The patrol: a `path` there and back, from inside the fort through the gate (120.58 125.18), down the ramp road
    (135,172; 165,200; 205,248) to the well (230 282; stop beside it, clear of its box and the boy Linas's round).
    About 200 m one way: check that it walks the ramp and the gate without getting stuck.
  * The archer: `radius 0` in the fort, by the target or looking out over the gate (implementer's choice).
* Two new decor models (`decor.tsv` rows with collision boxes): a guards' tent (linen or hide on poles, room for two;
  no interior) and an archery target (a straw butt on a wooden stand, a few arrows in it). Both inside the palisade,
  the target against it with a clear shooting line, away from the gate.
* The talk that calls the fort empty changes: the elder's fort topic (`content/talk/laumkiemis/vaidotas.txt`, "Now the
  palisade stands empty"); region.map's comment ("empty for now"). Glossary: Ąžuolkalnis. A topic each: the patrol the
  road and the village, the archer the fort and the view.
* A unit test for the patrol's path if walkers need new code (none expected). `bin/mapcheck` clean.
* Not here: the archer teaching bow (plan [skill-teachers](skill-teachers.feature.draft.opus.md)), night watch.

Open (the user's; else the implementer's choice):
* Does the archer shoot at the target now and then (an idle loop with the bow clip and a flying arrow), or only stand?
  Default: only stands.
* Do these two come on top of village-guards' two or three in Laumkiemis? Default: on top.

## Play-test

* A play script at the fort's gate: the tent and the target inside, the archer at the post, both talk. Follow the
  patrol down the ramp to the well and back up.
