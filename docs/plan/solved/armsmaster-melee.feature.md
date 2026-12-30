# Armsmaster helps melee weapons only

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-29, waiting for the user's play-test. Was: draft 2026-12-29, size S, needs nothing first.

## Idea

The user, 2026-12-29: "Armsmaster helps melee weapons only. For balance reasons." Today it helps bows and crossbows as much (plan
[passive-skills](passive-skills.feature.md)). With the weapon ranges to come, whose bonus adds to the damage, a bow master's two arrows
would leave the melee fighters behind.

## Plan

* A shot gets nothing of Armsmaster: no attack, no damage, no shorter recovery, at any rank. Melee blows keep all of it (the off hand
  too), the fist still gets none.
* Code: `rangedAttack` (character_stats.cpp) leaves `armsmaster` and `armsDamage` at 0; `recoverySeconds` (combat.cpp) adds
  `armsmasterSpeed` for a melee weapon only (its `armed` stays false for a shot). The bow's and crossbow's own ranks keep their speed.
* The Stats page: the Shoot row and its damage row say nothing of Armsmaster (today the damage text always names it, "+0" too).
* Texts: the skill's in `skills.tsv` ("Mastery of every weapon (not the fist)" becomes every melee weapon), the comments at
  `armsmasterAttack` (character.h) and `SPEED_POINT` (combat.h).
* Docs: design/skills.md ("armsmaster (all weapons)"; Misc skills, "any weapon"), glossary (Armsmaster).
* Old saves: a character who has the skill keeps it, no points come back.
* Tests: with Armsmaster at each rank a bow's and a crossbow's attack, damage and recovery are those without it, a sword's are
  better; the case "with a weapon (bow too)" in `passive_skills_test.cpp` changes with it.

## Play-test

* `tests/play/armsmaster-melee.txt`: a grandmaster of Armsmaster with a sword and a bow. The Stats page: Attack and its damage name
  Armsmaster, Shoot and its damage do not.
* The Skills page's text of Armsmaster says melee weapons.
