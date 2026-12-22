# An item you cannot identify does not say what it takes

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

The user, 2026-12-22: remove the notice that names the level of Identify item an item needs. "If you cannot identify, you
don't know what level of identify you need. It has to have some small secrets that you have to find out yourself."

## Repro

1. Eglė's screen (Identify item 1), right-click an unidentified potion.

## Expected

The refusal says that it failed, no more: "Eglė cannot identify the Unknown potion". The info box says that it is not
identified, not the power it takes.

## Actual

"The Unknown potion needs Identify item 2: Eglė has 1"; the info box "Right-click to identify (Identify item 2)".

## Fixed when

* `tests/unit/character_screen_test.cpp`: both texts without a number; they fail before the fix.

Not touched: the Repair skill's same texts ("The Sword needs Repair 4: best is Darius with 3"); the user's to say.

## Play-test

* `bin/game --play tests/play/identify-no-hint.txt`: Eglė's screen. Hold the right button on the Unknown potion: the
  message "Eglė cannot identify the Unknown potion", the box "Not identified", no level anywhere.
