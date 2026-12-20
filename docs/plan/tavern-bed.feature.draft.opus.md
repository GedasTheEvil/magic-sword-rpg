# A bed at the tavern: rest the night for gold, no food

Status: draft 2026-12-17, size S, needs [talk-options](talk-options.tooling.draft.opus.md) first.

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

## Play-test

* At the tavern with a hurt party: Rent a room; health and mana full, the clock moved on, the food count the same.
