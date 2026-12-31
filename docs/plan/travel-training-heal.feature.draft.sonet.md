# Travel and training heal the party; a fed journey cures weakness

Status: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: travelling and training heal the whole party, because they rest during the nights of travel.
Travelling cures weakness when there is enough food, but no other condition.

The same day: training takes time, at least 24 hours for levels below 15, 2 days from 15 to below 30, 3 days beyond. Training cures weakness too.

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
| a level trained | full, the whole party | cured, the whole party (the user) | stay |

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
* Training takes days by the character's level before it, as the price does (assumed): 1 to 14 one day (24 hours), 15 to 29
  two, 30 and up three (30 itself: assumed). A rule `trainingDays(level)` in `training.*`.
* Each level of each character takes its own days, one after the other: four characters a level each below 15 are 4 days
  (assumed). It eats no food (assumed).
* The time goes the way of the steam bath and the rented room: `TalkAct::minutes` from the Train case in
  `talk_options.cpp`; the caller passes it on the clock. A refused training passes none.
* The same trap as on the road: the caller passes the minutes after `trainLevel` has healed, so the drain of those days
  would undo the heal. Heal after the days and their drain.
* Whole days end at the same hour, so the hall is still open. Check what else days do while a talk is open: bounties
  lapse, buffs end, the coach's weekday changes, fort buildings finish, the calendar moves on.
* The tile and `trainText` say the days: "Train to level 3 for 100, 1 day" (wording assumed; it must fit the tile).
* Texts: the travel prompt and the arrival line stay as they are; `trainText` adds that the party is rested (assumed).
* Unit tests (`travel_test.cpp`, `training_test.cpp`, `rest_test.cpp`): each row of the table; the days at levels 1, 14, 15, 29, 30; dead, stoned, diseased,
  poisoned, afraid, unconscious; 0 days; a refused training. `training_test.cpp` expects a wound to stay
  (`healthMax - 3`): change it to the new rule.
* Docs: `design/travel.md` (Walking and the coach), `design/party.md` (Levels at a training hall; Conditions, the cures),
  the comments in `travel.h`, `training.h` and `rest.h`.

## Play-test

* A hurt party with a weak and a poisoned member, food for the road: walk from Pagirys to Kernavė. All arrive with full
  health and mana, nobody weak, the poisoned one still poisoned.
* The same with too little food: full health, everyone weak.
* By coach with no food: full health, nobody weak.
* Train one level at Gedgaudas' tent with the others hurt: the whole party has full health, nobody is weak.
  The date is one day later; a character of level 15 to 29 takes 2 days, from 30 on 3 (Hartwig in Kernavė up to level 20).
