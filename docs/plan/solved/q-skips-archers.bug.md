# Q stops at a character without a bow, the next archer never shoots

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Bug

The user, 2026-12-22: a ranged attack (Q) does not move on to the next available character. One without a bow "attacks
the air", and only after everyone got their turn does it come back to the one with the bow.

Reproduced headless (Darius (1) and Eglė (4) with bows, no monster in view, Q every 20 ticks):

* Real time: Darius shoots, then every Q does nothing until he has recovered. Eglė never shoots.
* Turn mode: Darius shoots, then Rūta (2) is the actor and each Q does nothing until B passes her turn.

The one without a bow spends no turn and no recovery, the press is just lost.

## Cause

`FightState::actor` (`src/rules/fight_state.cpp`) takes the selected character if ready, else the first ready one,
without asking whether that one can do the attack. `shootFree` then returns false (no ranged weapon) and `attack` says
"<Name> cannot reach the <monster>" (`chooseBlow` gives `Blow::None`), with nobody else tried.

## Plan

* The one who acts is the selected character if it is ready and can make the blow, else the next in party order after it
  (wrapping round) that is ready and can. "Can": `chooseBlow` at the target's distance and reach is not `None`; for a
  free shot it is `Shot`. One helper with the test as a parameter, used by `attack` and `shootFree`; spells keep their
  rule.
* A click on a monster and a free shot by click take the same rule: they go through the same two functions.
* Nobody ready can: nothing is spent. If somebody is ready but none can reach a target, today's "cannot reach" line for
  the selected (else the first ready) one stays. A free shot without any ready archer stays silent.
* Turn mode: Q goes to the next character that has not acted and can. Those passed over keep their turn (they may still
  cast or pass with B), so afterwards the actor is again the first that has not acted. One that passed with B must not be
  picked: only `TurnMode` knows it (its recovery is 0), so hand the attack who may act.
* The selection itself does not move in real time (as today).
* This changes a choice of plan free-shot ("without a bow it does nothing, no other archer steps in"): correct the Free
  shot and Attacking paragraphs of design.md, and free-shot's play-test line "Key 2 (Rūta, no bow), then Q: nothing".
* Unit tests (`fight_state_test.cpp`), seen to fail first: archers 1 and 4, two free shots in a row are by 1 and 4;
  selected 2 without a bow, Q shoots with the next archer; a monster out of melee reach is shot by the archer, in reach
  the selected one strikes; nobody can: nobody recovers. Turn mode: one passed with B is not picked, one passed over can
  still act.
* Scenario: two archers, `key q` twice, `expect arrows == 2`.

## Play-test

* `bin/game --play tests/play/q-skips-archers.txt` (Darius and Eglė with bows): Q twice quickly: both shoot. Select Rūta
  (2), Q: an archer shoots. Enter (turn mode), Q twice: both shoot, Rūta and the third may still act.
