# Animals fight back while at half health or more, then flee

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs [cows-from-set](cows-from-set.feature.md) first.

## Idea

The user, 2026-12-26: animals fight back when attacked if 50 % or more of their health remains, and flee afterwards. This
replaces "they never fight" of plan [village-animals](village-animals.feature.md).

## Rule

* A hit on a `timid` animal that leaves it at 50 % health or more: it turns on the party, chases and attacks. Below 50 %:
  it flees, as today. The health after the hit counts; exactly half still fights (the `coward` nerve's limit).
* Once it flees it does not turn back to fight, healed or not, until it has gone home and calmed down.
* It never starts a fight. A click still does not attack it ("Cow can't talk").
* All animals: farm animals, dogs, donkeys, horses, hens, birds. A sparrow (1 health) dies at a hit anyway. The party
  coming within `shy` metres still only scatters the hens and birds.

The agent's choices, open to change: its kind that sees the hit flees as today, only the one hit fights; it gives up and
goes home when it loses the party, as a monster does; a harnessed horse fights by the same rule; the sacred forest's
reputation loss stays, for the party struck first.

## Plan

* `src/world/monsters.cpp`: `turnOn` sends every `Timid` one to `Flee`; split the one hit from the kind that saw it. The
  `Chase` / `Attack` states then need the 50 % check for `Timid` whatever the row's `nerve` (all are `reckless` today).
  Afterwards it is a calm animal again, not `hostile`. Check turn mode, fear and calm (plan monster-conditions).
  A bird fights on the ground or in the air: the implementer's choice.
* `monsters.tsv`: `attack` 0 and `damage` 1d2 on every animal row are placeholders. Weak but felt: hen and birds 1, goat and
  dogs 1d3, cow and donkey 1d4, horse 1d6 as a start; `reach` 1 checked against each body. Rewrite the comments on `timid` there
  and in `tables.h`, `monsters.h`.
* Clips: `ANIMAL_CLIPS` (`src/model/model_info.h`) has no `_att`; add it, optional, with a lunge or the idle when missing.
  * From the set (`animal_set.py`): dogs a bite, donkey and horses a kick or a headbutt. The cow's file has
    `Attack_Headbutt` and `Attack_Kick`; look the others up in their `.blend`. A kick needs the animal's back to the party:
    prefer the headbutt or bite.
  * Ours: the goat (`farm_animals.py` has `att_params`, used by the bear) a head butt; hen, crow, sparrow (`birds.py`) a peck.
* Saves: a fight under way and an old save both load; anything new saved gets a tag and a default.
* Unit tests (`monsters_test.cpp`, `fight_state_test.cpp`): a hit leaving 50 % makes it chase and bite; 49 % makes it
  flee; it crosses the limit mid-fight; its kind flees; no return to the fight; `shy` alone never starts one. Existing
  tests that expect a flight on any hit change with the rule.
* Docs: design.md (Animals, Monsters' temper), glossary.md.

## Play-test

* `bin/game --play tests/play/animals-fight-back.txt`: Pagirys, by the pen. Hit a cow lightly: it comes at you and butts;
  the other cows run.
* Keep hitting: below half health it turns and gallops off, and does not come back to fight.
* Hit a dog and a goat: the same, each with its own attack.
* Walk among them without attacking: none attacks.
