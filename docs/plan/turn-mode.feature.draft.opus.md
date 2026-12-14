# Turn mode: Enter stops the world, characters and monsters act in recovery order

Status: draft 2026-12-14, size M, needs first: [monster-combat](monster-combat.feature.draft.opus.md).

## Idea

From the monster-combat grill (the user, 2026-12-14; design.md Combat, Turn mode). MM's turn-based combat on a key,
built on monster-combat's recovery times.

## Plan

* Enter switches it on, only while a living monster is within about 20 m (otherwise a message says none is near);
  Enter again, or no living monster within 20 m, switches it off.
* While on: the world clock stops between actions (monsters, missiles, clips); the actors (four characters, the
  monsters within range) act in the order their recovery ends. A character's turn waits for the player: attack (Q, a
  click), or a step (one walk step is its action, with a recovery); a monster's turn runs its AI for one action.
* A banner over the view says the turn mode is on; the acting character's portrait is marked.
* Rules in `src/rules/` (GL-free): the turn order from recovery times, unit-tested; the game loop drives it.
* A scenario: rats near, Enter, the order of actions in the message line, a shot with the banner; Enter off.

## Play-test

* `bin/game --map content/maps/test-region`: near the rats press Enter: the world stops, the banner shows; Q attacks
  in turn, the rats bite in theirs; Enter again: real time.
