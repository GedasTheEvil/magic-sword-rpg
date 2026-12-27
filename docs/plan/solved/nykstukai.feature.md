# The nykštukai: the little people of the abandoned fort

Status: solved 2026-12-27 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs nothing first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)): the nykštukai have moved into the burnt village, the fort and the mine: MM7's goblins in their role, little underground people of Baltic
folklore. Enemies all through the fort's arc; a peace comes only later, on the Pagan path (plan [nykstukai-city](../nykstukai-city.feature.draft.opus.md)).

## Plan

* One skinned `.glb` with coats and gear for three tiers ([modeling.md](../../modeling.md#skeletal-models)): a digger (pick), a fighter (axe, shield), a
  wire-smith (throws sparks or a hammer). About 1.1 m, broad, bearded, grey; dressed in felt and leather. No goblin, no copy of MM's.
* `monsters.tsv`: a family of three, hostile, wounded ones flee, for a party of level 8 to 12 (the agent's numbers; the bog cave's dead
  beside them as the measure).
* Loot: gold, gems, foreign coins; the black wire is a quest item of plan [vilkakalnis-mine](../vilkakalnis-mine.feature.draft.opus.md).
* The test region gets the three. Tests: the rows; a scenario with a fight. Docs: game-lore.md, design.md (Monsters), glossary.md, credits.

## Play-test

* `bin/game --play tests/play/nykstukai.txt`: a level-10 party on the test region's southern grass, the three in a row 24 m ahead.
* Walk up: about 18 m away they come. Digger (pointed felt hat, pick), fighter (iron helm, axe, round shield), wire-smith (bald, leather apron,
  hammer). Told apart at a glance? Little people, not children and not goblins?
* The smith flings sparks from afar; the wounded run, the digger first. Fight fair at level 10?
* Loot: gold, now and then a garnet or foreign coins.
