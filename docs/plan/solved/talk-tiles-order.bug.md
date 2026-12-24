# Talk tiles: quests first, then services, then topics

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

## Repro

1. Talk to Vaidotas with Skirmantas' pot (plan [errand-gifts](../errand-gifts.feature.md)): "A favour" is behind "More".
2. The same: "Rent a room" at the inns, a rank's tile at Milda's, the duke's quests.

## Expected

What the party came for is on the first page.

## Actual

The topics come first and fill the page; quests and services land on the second one.

## Fix

One rule in the code (`talkOptions`, talk_options.h): quests, then services, then topics, then "Leave" ("More" before it
as ever). A finished quest's tile, nothing left to do there, comes after the topics (corrected 2026-12-24). Services in
this order: trade, food, bed, cure, heal, donate, steam, the lessons (knowledge, skills, ranks), train,
hire; a stable's coach is one too, after its keeper's others. The talk files keep their order.

## Fixed when

* `tests/unit/talk_options_test.cpp`: the order for every shipped person.
* The kept scenarios that click tiles take the same ones as before (compared by a log of every tile taken, before and after).

## Play-test

* `bin/game --play tests/play/talk-tiles-order.txt`: before Vaidotas' house with the pot: "A favour" is on the first page.
* `bin/game --play tests/play/talk-tiles-order.inn.txt`: Lyubava's tavern: "Buy food" and "Rent a room" first, then her topics.
