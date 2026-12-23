# Ąžuolkalnis: a guard on patrol, an archer, a tent, an archery target

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size M, needs [village-guards](village-guards.feature.md) first.

## Idea

The user, 2026-12-22: the hill fort by Laumkiemis (Ąžuolkalnis) is empty. One guard patrols, walking between the fort
and the village well; one archer is stationed in the fort. The fort gets a tent for the guards and an archery target
for practice.

## Plan

* Both are Baltic village guards: the model, clips, talk and `baltic_guard` fight row of plan
  [village-guards](village-guards.feature.md). The archer: the same body with the bow in hand, another face.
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
* Not here: the archer teaching bow (plan [skill-teachers](skill-teachers.feature.md)), night watch.

Open (the user's; else the implementer's choice):
* Does the archer shoot at the target now and then (an idle loop with the bow clip and a flying arrow), or only stand?
  Default: only stands.
* Do these two come on top of village-guards' two or three in Laumkiemis? Default: on top.

## As built (2026-12-22)

* Skomantas is the patrol (Dargis' model, his own portrait and talk), Vykintas the archer (`baltic_guard_3`, a new face).
  Both on top of the village's three guards, both fight as `baltic_guard`.
* The patrol: from the fort's middle through the gate, down the ramp road to the well and back, about 210 m one way, 3
  to 4 minutes; he stands a few seconds at each point, as every walker does. No new code.
* Vykintas only stands, twelve paces from the target (the draft's default); he does not shoot at it.
* `guard_tent` and `archery_target` in `tools/blender/models/village.py`; no way into the tent. A barrel beside it.
* The elder's fort topic says that two guards keep the fort now.

## Play-test

* `bin/game --play tests/play/fort-guards.txt`: before the fort's gate. Inside: the tent, the target with arrows in it,
  Vykintas; he and Skomantas talk.
* Follow Skomantas down the ramp to the village well and back up: he does not get stuck.
* The elder Vaidotas (topic Ąžuolkalnis) speaks of the guards.
