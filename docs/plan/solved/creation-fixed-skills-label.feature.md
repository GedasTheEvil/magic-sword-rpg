# Character creation: no "(the class's)" after the class skills

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

## Idea

The user's ask (2026-12-22): on the character creation screen the class's two fixed skills read "<Skill> (the class's)".
It is already visible that they are not a choice, so the suffix is noise: remove it.

## Plan

* `PartyCreateView::skills` (`src/game/party_create_view.cpp`): draw the fixed skill's name alone, without
  `" (the class's)"`. Place, font and dim ink stay.
* Play script `tests/play/creation-fixed-skills-label.txt`: `party create` (docs/testing.md), so it starts on the
  creation screen. Look at a `shot` of it.

## Play-test

* `bin/game --play tests/play/creation-fixed-skills-label.txt`: under "Skills" the two class skills show their names
  only, dim as before.
* Change the class: the two names change, still with nothing after them.
