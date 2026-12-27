# A balance report: experience, gold and danger per map against the party level

Status: solved 2026-12-27. Was: draft 2026-12-26, size M, needs nothing first.

## Problem

The user, 2026-12-26. Nobody sees what a map pays or how hard it is without counting by hand, and every plan with a fight
simulates its own once and throws the simulation away (bog-cave). Since plan
[kill-experience-minimum](kill-experience-minimum.bug.md) a kill pays a full party four times as much: the bog cave gives 2490
each, 618 before.

## Plan

* `tools/balance.py [MAP...]`, a table per map, from `monsters.tsv`, `quests.tsv` and the map files:
  * experience each of all monsters (their `count`), and of the quests given or met there;
  * gold: corpses, chests, quests, on average;
  * the level a party has after it, in the order the maps are met (`experienceFor`, design.md: 1000 x (L - 1) x L / 2);
  * danger at a level: the blows to kill each monster, the blows it needs to kill a member, by the hit chance of the rules.
* The order of the maps and the party's level at each: a short list in the tool's own table, open to the user's change.
* The danger from the game's own rules, not a second copy in Python: a small C++ program beside `tools/tablecheck/`
  that links the rules and prints the numbers.
* It reports, it does not judge: no check in `make check`, no number changed. Balance is the user's.
* Tests: a small table and map with known sums. Docs: development.md, where-is-x.md.

## Fixed when

`tools/balance.py` prints every shipped map; its bog cave line says 2490 experience each, its bat cave 128.
