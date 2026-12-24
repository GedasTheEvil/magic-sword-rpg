# The prompt at a door names the building, not its id

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

## Repro

1. Stand before the prince's door in Belozersk, the bathhouse in Kernavė, the scriptorium in Ritterburg.

## Expected

"The prince's terem: Space to enter": the building's name, as its screen's title says it.

## Actual

"Prince terem: Space to enter": made from the id in buildings.tsv.

## Fix

`buildingName` (links.h): a door to a screen has its buildings.tsv row's name; only a building without a row, and a map, is
named after its id. The held right-click's "Door to ..." too.

## Fixed when

* `tests/unit/links_test.cpp`: `buildingName`, `doorPrompt`; every shipped building's prompt fits the message line.

## Play-test

* `bin/game --play tests/play/door-prompt-names.txt`: before the prince's door: "The prince's terem: Space to enter".
* Any other door in a town: its name as on its screen.
