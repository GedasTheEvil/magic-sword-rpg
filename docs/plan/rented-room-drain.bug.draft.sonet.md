# Rented room and fort rest: poison and disease drain after the heal

Status: draft 2027-01-02, size S, needs nothing first.

Found while implementing [travel-training-heal](solved/mechanics.travel-training-heal.feature.md), which has the same trap and
its solution.

## Repro

1. A hurt party with a poisoned member, more than 49 health at most.
2. Rent a room at an inn, or take the rest tile in the own fort.

## Expected

The poisoned member wakes with full health, as after a rest outdoors: the night's drain comes before the heal. The
poison stays and drains on from there.

## Actual

`rentBed` (`src/rules/shops.cpp`) and `Kind::Rest` (`src/rules/fort_page.cpp`) call `rested` at once; the 8 hours or
more (`bedMinutes`) pass after it, and their drain is taken from the healed health: 1 every 10 minutes for poison, so
48 or more, down to 1 health. Seen in the code, not yet played. Disease: the same order, but a rest gives the diseased
no health, so only the waking is affected.

## Plan

* Set `TalkAct::rests` in both acts (`talk_options.cpp` for the room, `fort_page.cpp`): `passServiceTime`
  (`world_update.cpp`) then drains the hours and heals again with `restOnTheWay`. `rested` stays where it is: it has
  already cured afraid and paralysed, which `restOnTheWay` leaves.
* A refused room (gold short) keeps `rests` false: it heals nobody.
* The steam bath passes time too, but is no rest: unchanged.
* Comments that name the training as the only user of the flag: `talk_options.h` (`rests`), `world_update.h`
  (`passServiceTime`), `link_screens.h` (`passTime`).

## Fixed when

* A test that names the plan fails before the fix and passes after it: a poisoned member through the act and
  `passServiceTime`, then `drainParty`, has full health and is still poisoned; once for the room, once for the fort.
* A refused room heals nobody and passes no time.

## Play-test

* A hurt party, one member poisoned: rent a room. All wake with full health, the poisoned one still poisoned.
* The same with the rest tile in the own fort.
