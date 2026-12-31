# Travel and training heal the party; a fed journey cures weakness

Status: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: travelling and training heal the whole party, because they rest during the nights of travel.
Travelling cures weakness when there is enough food, but no other condition.

## Today

* `makeJourney` (`src/rules/travel.cpp`): passes the days, takes the food or the fare; short of food everyone who eats
  is weak. It heals nobody and cures nothing.
* `trainLevel` (`src/rules/training.cpp`): the trained character's health and mana rise with the maxima, a wound stays;
  the others get nothing. No time passes.
* `rested` (`src/rules/rest.cpp`), a night's rest: full health and mana for all who are not dead or stoned (the diseased
  only wake, with 1 health); weak, afraid and paralysed go.

## Plan

Points marked (assumed) are the agent's reading, not the user's word.

| | Health | Weak | Other conditions |
|---|---|---|---|
| on foot, enough food | full | cured | stay |
| on foot, short of food | full (assumed) | everyone who eats arrives weak, as today | stay |
| by coach | full | cured: it needs no food (assumed) | stay |
| a level trained | full, the whole party | stays (assumed: the user names travel only) | stay |

* Mana comes back full too, as after a rest (assumed).
* As in a rest: nothing for the dead and the stoned; the diseased get no health, they only wake; the unconscious wake
  with their health (assumed). Health above the maximum is not cut.
* Afraid stays, though a rest cures it: the user's "no other conditions". Paralysis wears off by its own time, as today.
* Split `rested`: a helper in `rest.*` that gives health and mana by these rules, used by `rested`, `makeJourney` and
  `trainLevel`; `rested` then clears its three conditions. A rest behaves as before.
* Trap: `drainParty` (`src/rules/world_update.cpp`) runs after the arrival and takes the poison and disease of all the
  days at once, so a poisoned character just healed would drop to 1 health. The road's drain must come before the heal,
  as in a rest: run it up to the arrival first (`drainedTo` moves with it), then heal. Test it through that order.
* `makeJourney` with 0 days (a door, a waking, Way Home) heals nobody. A refused training heals nobody.
* Training still passes no time (assumed): the heal comes with each level paid for.
* Texts: the travel prompt and the arrival line stay as they are; `trainText` adds that the party is rested (assumed).
* Unit tests (`travel_test.cpp`, `training_test.cpp`, `rest_test.cpp`): each row of the table; dead, stoned, diseased,
  poisoned, afraid, unconscious; 0 days; a refused training. `training_test.cpp` expects a wound to stay
  (`healthMax - 3`): change it to the new rule.
* Docs: `design/travel.md` (Walking and the coach), `design/party.md` (Levels at a training hall; Conditions, the cures),
  the comments in `travel.h`, `training.h` and `rest.h`.

## Play-test

* A hurt party with a weak and a poisoned member, food for the road: walk from Pagirys to Kernavė. All arrive with full
  health and mana, nobody weak, the poisoned one still poisoned.
* The same with too little food: full health, everyone weak.
* By coach with no food: full health, nobody weak.
* Train one level at Gedgaudas' tent with the others hurt: the whole party has full health; a weak one stays weak.
