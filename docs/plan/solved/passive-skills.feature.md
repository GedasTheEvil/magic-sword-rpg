# Passive misc skills: Bodybuilding, Meditation, Learning, Armsmaster

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

Four misc skills in skills.tsv do nothing yet. The user, 2026-12-20: MM7's rules for all four. A rank factor
(MM7's): normal 1, expert 2, master 3, grandmaster 5; a skill's power is its level times its rank's factor (unknown: 0).
Note: Identify item's `identifyPower` (character.h) uses 1, 2, 3 and "grandmaster identifies anything": keep that one
as it is, the new factor is its own function: `rankFactor` and `skillPower` in character.h (plan alchemy-base made
them; reuse them).

## Plan

* **Bodybuilding**: maximum health + power x the class row's `health_gain` (classes.tsv). A fighter (gain 5) with
  Bodybuilding 5 at expert: + 50.
* **Meditation**: maximum mana + power x the class row's `mana_gain`. A class without mana (casting none) gets none.
* **Learning**: experience the character gets (combat's `shareExperience`, quest rewards: every way it is given)
  + (9 + power) %, rounded down; unknown skill: no bonus. Applied per character, after the split.
* **Armsmaster**, MM7's ranks, with any weapon (bows and slings too; not unarmed):
  * normal: attack + level;
  * expert: also the blow's recovery shorter: each level takes a share off it as a speed point does
    (`SPEED_POINT`, combat.h), within the existing minimum;
  * master: also damage + level;
  * grandmaster: attack and damage + 2 x level.
* Max only (the user): Bodybuilding and Meditation raise the maximum; raising the skill leaves current health and
  mana as they are (as an enchanted item does). No condition gates any of the four.
* The Stats page shows the new maxima and attack / damage (they come from the same functions); the skills' text in
  skills.tsv says what each rank does.
* design.md Party: the four rules under Skills. Unit tests: each formula per rank, one level-0/unknown case, the
  fighter example above, Learning on a split and on a quest reward, Armsmaster's recovery within its minimum.

## Play-test

* `bin/game --play tests/play/passive-skills.txt` (a fighter with Bodybuilding and Armsmaster at expert, a sorcerer
  with Meditation and Learning): the Stats page shows the higher health, mana, attack; raise Bodybuilding on the
  Skills page: the maximum goes up, current health stays; kill a rat: the sorcerer gets more experience than the
  split alone.
