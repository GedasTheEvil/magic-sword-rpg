# Key rebind: A D strafe, X jumps, Space uses, Enter for the turn mode, Q attacks

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size S, needs nothing first.

## Idea

From the monster-combat grill (the user, 2026-12-14): the keys move to make room for combat. design.md Movement already
lists the new keys.

## Plan

* `src/game/main.cpp` (movement input near `in.jump`, the use key near `use()`):
  * A D strafe in both camera modes (today they turn in the fixed mode); left and right arrows turn; up and down walk.
  * Q E no longer strafe; Q is the attack key (it does nothing until monster-combat), E is free.
  * X jumps (was Space).
  * Space uses: a door, a building, later taking an item (was F or Enter). F is free.
  * Enter no longer uses: it is the turn mode's key (it does nothing until turn-mode). On the party creation screen,
    the building screens and the travel prompt Enter keeps confirming (`link_screens.cpp` takes Enter and F: Enter
    and Space there; check the main menu draft's keys agree).
* Scenarios: the `use` command sends Space (`scenario.cpp`); scenarios with `key Return` or `key A` / `key D` that
  meant use or turn (grep `tests/scenarios`, the solved ones too) get the new keys, and still pass.
* Any key list shown in the game or docs (README, development.md, testing.md): the new keys.
* A scenario: strafe with A, jump with X, use a door with Space.

## Play-test

* `bin/game --map content/maps/test-region`: A D strafe in both modes (Tab), arrows turn, X jumps, Space opens a
  door; F, E and Enter do nothing.
