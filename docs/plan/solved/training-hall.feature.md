# Training hall: levels for gold, skill points, health and mana

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-20, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20 (the project's gaps): experience piles up and the Stats page says "a training hall trains it", but
nothing raises a character's level, and skill points come only from the debug option. With no level-ups, nothing
else in the progression (skills, ranks, promotions) can happen in play. The rule is decided in
[design.md](../../design.md#party) (Levels at a training hall); this plan builds it.

## Plan

* A training hall is a master: a person whose talk file has a `trains MAX` line (as `teaches`; as built): their
  "Train a level" tile trains the selected character's next level, with enough experience (`canTrain`) for gold, up
  to MAX; their offer under the greeting says the cap and the price.
* Price per level: `TRAINING_PRICE` (50) x the level the character has, in code beside `experienceFor` (as built:
  the experience thresholds and skill costs are code too).
* A level up: `level + 1`; skill points 5 + level / 10, MM6's (the user, 2026-12-20; the new level's, rounded down); health and mana
  maxima by the class gain and the endurance or casting bonus ([design.md](../../design.md#party)); the message line
  (no smile: the faces have no such expression yet). One level per click; a character with experience for several needs several.
* Where (the user, 2026-12-20): Laumkiemis has one, training up to level 10, so the first village has progress. Its
  building (as built): the elder's house, his brother Gedgaudas, the old warrior (npcs.tsv, a portrait, talk).
  Kernavė's hall trains higher: left out here (no Kernavė yet), its master comes with plan kernave-districts (a
  `trains` line, nothing more).
* Save: level, skill points and maxima are saved already; check, a new tag only if something new is kept.
* Unit tests: the level, points, health and mana after training; the hall's cap; not enough gold or experience.

## Play-test

`bin/game --play tests/play/training-hall.txt` (at the elder's door; Darius has experience for 2 levels, Rūta 1,
Bruno none, Eglė 9; 3000 gold):

* Enter the elder's house, pick Gedgaudas: he offers training up to level 10 for 50 gold a level.
* Select Darius (1), "Train a level" twice: level 3, 150 gold spent, skill points and health up; a third time he
  refuses ("needs 6000 experience"). Bruno (3): refused, no experience.
* Eglė (4): train to level 10 (gold falls each time); at 10 he says no one here trains past it.
* Check the Stats and Skills pages: level, health, mana and skill points match.
