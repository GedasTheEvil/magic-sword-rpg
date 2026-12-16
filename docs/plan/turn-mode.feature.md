# Turn mode: Enter stops the world, characters and monsters act in recovery order

Status: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [monster-combat](solved/monster-combat.feature.md).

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

## Done

* Enter on and off, anywhere: no monster needed, it never ends by itself (the user 2026-12-16, replacing the 20 m
  rule above)
  (`TurnMode`, `src/rules/turn_mode.*`, unit-tested).
* The world (fight, villagers, clock, monster clips) runs only while no character can act, a missile flies or a step
  runs; a character whose recovery ended stops it and is selected (on a tie the first in party order). Its turn: Q or a
  click attacks, a spell, a walk key a step (0.5 s of walking, 1.5 s recovery). Turning and looking are free.
* Added (implementer's choice; the key B, MM6-8's, the user 2026-12-16): B lets the turn pass (1 s recovery): a melee character that reaches no monster would
  otherwise have to step.
* The banner over the view: whose turn and the next four in `turnOrder` (the able characters, the hostile monsters
  within 20 m); the acting portrait in a gold frame.
* Scenario `tests/scenarios/turn-mode.txt` (field `turn`: 0 off, 1 a turn waits, 2 the world runs).

## Play-test

* `bin/game --play tests/play/turn-mode.txt`: Enter: the world stops, the banner names Darius's turn, his portrait
  framed gold; the rats freeze.
* Q attacks in turn (or W a step, B passes); after all four the rats move and bite in theirs, then the next turn.
* Enter again: real time. Enter far from any monster: the turn mode too (walking is step by step).

## Play-test feedback

### Round 1 (2026-12-16)

- [ ] two separate party phases as in MM7, an attack phase then a walk phase, with an indicator of the most steps allowed, no walking in the attack phase, an attack in the walk phase ends it. Monsters get the same phases: in their walk phase all monsters that can walk do
