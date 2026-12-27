# One list of the things in reach: use, click, hint and look read the same kinds

Status: draft 2026-12-27, size M, needs nothing first.

From the architecture review of 2026-12-27.

## Problem

What the party can use (a corpse, a villager, a door, a chest, a trap, a plant, a switch) is listed by hand in five places of
`src/game/exploration.cpp`: `use()`, `clickView()`, `lookAt()`, `updateHints()` with a `...Near_` member each, and the reset of those members in
`enterWorld()`. Chests, traps, spell marks and plants each had to find all five; the reset already misses `chestNear_`. The file is the second
most changed one: 21 of the last 58 plans that touched `src/`.

## Plan

* One list of kinds in `src/game/reach.h`, in the order `use()` asks them. A kind says: the one in reach, the one under a ray and how far, its hint, its
  name for a look, what using it does, "too far" for a click.
* `use`, `clickView`, `lookAt` and `updateHints` walk the list. One member holds what is near (kind and number), reset in one place.
* The aimed spell and the living monster stay in `clickView`: they are fighting, not using.
* Keep the differences there are on purpose (a door's slack in a look, a chest behind a wall) as the kind's own.

## Must not change

Which thing wins when two are in reach, any text.

## Check

* `make check`; the scenarios of doors, chests, traps, foraging, talk and looting before and after.
* A unit test: the order of the kinds. A test that coming back to a map with a chest in reach shows its hint (`chestNear_`).
