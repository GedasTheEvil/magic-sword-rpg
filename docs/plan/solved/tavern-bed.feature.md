# A bed at the tavern: rest the night for gold, no food

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-17, size S, needs [talk-options](talk-options.tooling.md) first.

## Idea

MM's tavern room: the tavern keeper rents a bed for the night. Left out of plan village-shops (its Buy food tile is
there; design.md Trade, "Not yet").

## Plan

* A `bed` column in `shops.tsv` (gold for the party's night; empty: none) and a "Rent a room (N gold)" tile beside
  Buy food on the keeper's talk.
* Taking it: the gold from the purse, then a rest as the rest screen's (src/rules/rest.h: health, mana, conditions
  cleared, 8 hours on the clock) without food and without the enemies check (inside the tavern), or until dawn (MM's);
  the message line says it. Refused without the gold.
* Unit tests: the rest without food, the gold, refused when short.

## As built (2026-12-22)

* `bed` in shops.tsv, Rimgailė 5 gold for the whole party, Aldona in Kernavė 8 (the agent's choice).
* 8 hours, or on until dawn when that is 8 to 12 hours off (`bedMinutes`).
* The clock jumps, no rest screen is shown.

## Play-test

* `bin/game --play tests/play/tavern-bed.txt` (19:00, Darius weak, 30 gold): enter, Rimgailė, More, Rent a room for 5:
  Darius is well, 5 gold less, the food the same.
* Leave: it is dawn.
* With less than 5 gold the tile is grey, its price red.
