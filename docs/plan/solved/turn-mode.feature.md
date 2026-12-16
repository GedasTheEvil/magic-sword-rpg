# Turn mode: Enter stops the world, characters and monsters act in recovery order

Status: solved 2026-12-16 (play-tested by the user). Was: implemented 2026-12-16, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [monster-combat](monster-combat.feature.md).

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

Round 1 replaced the recovery-order turns with MM7's phases (the user 2026-12-16):
* Enter on and off, anywhere: no monster needed, it never ends by itself (the user, replacing the 20 m rule above).
* A round: the party's attack phase (each able character once in party order, selected and framed gold: Q, a click
  or a spell acts, B passes; no walking), its walk phase (5 steps of 1 m, pips under the banner; used up, B, or an
  attack or spell, which is not made, ends it), the monsters' attack phase (each in reach strikes once, 0.6 s apart),
  their walk phase (1.25 s of world time, no blows). Between them the world stops (fight, villagers, clock, monster
  clips); missiles fly on. Turning and looking are free (`TurnMode`, `TurnPhase`, `src/rules/turn_mode.*`,
  unit-tested).
* The banner names the phase and who acts.
* Scenario `tests/scenarios/solved/turn-mode.txt` (field `turn`: the phase, 0 off).

## Play-test

* `bin/game --play tests/play/turn-mode.txt`: Enter: the world stops, the banner says Darius acts, his portrait framed
  gold; W does not walk. Q attacks (or B passes) for each of the four.
* The walk phase: 5 pips under the banner; walk, the pips empty, at 5 m the party stops; B (or Q) ends it early.
* The monsters strike one by one, then move; a new round starts with Darius. Enter again: real time.

## Play-test feedback

### Round 1 (2026-12-16)

- [x] two separate party phases as in MM7, an attack phase then a walk phase, with an indicator of the most steps allowed, no walking in the attack phase, an attack in the walk phase ends it. Monsters get the same phases: in their walk phase all monsters that can walk do
