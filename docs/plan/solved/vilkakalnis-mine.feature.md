# The old mine under Vilkakalnis: sky-iron, black wire and the scouts' trail

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-28, waiting for the user's play-test. Was: draft 2026-12-26, size L, needs [vilkakalnis-region](vilkakalnis-region.feature.md) first.

## Idea

The user, 2026-12-26 (the grill on Vilkakalnis; the whole arc: [game-lore.md](../../game-lore.md#vilkakalnis)). A black stone fell from the sky on the hill 35 years ago; the villagers dug for its **sky-iron**; the devil worshippers came for it and burnt the
village. Their scouts come back every few years, few and hidden, and trade with the nykštukai, who draw the metal into **black wire** (the
agent's proposal, not refused). The last load has already gone: whatever the party does, the link to Saturn will open.

## Plan

* An indoor map (plan [dungeon-draft](dungeon-draft.tooling.md) helps, not needed): the villagers' old galleries, the nykštukai's workshops, the
  crater of the stone, and at the bottom the **shut gate of the nykštukai's city**: no key, no way in before the path choice.
* Hard for level 10 to 12. Traps and a secret door. A real treasure: about 5000 gold, most of a tavern (plan fort-buildings).
* The clues are things, not talk: foreign coins and cloth in the hoards, a tally of loads, wire half drawn, a small **black cube**. Nobody can
  read the scrolls. The steward says what he makes of each, and no more.
* A quest of the steward's, with an award. It must be **done before the raid** can come (plan [fort-raid](../fort-raid.feature.draft.opus.md)).
* The same metal turns up in other places later: single pieces, no plan yet.
* Tests: mapcheck clean; the quest; a scenario to the gate. Docs: design.md, game-lore.md, glossary.md.

* On the map already (plan vilkakalnis-region): the mouth, a plank door at 330 117.6 in the hill's north side, no `door` line yet; its guards are keyed `mine_*`.

## Built (2026-12-28, the agent's choices)

* The map: 10 rooms on four levels, 0 to 12 m down, drafted by `dungeon_gen.py`, the crater's rings and the plates after. Two ways to the gate.
* Two quests, stages of one errand: "The old mine" (`kill`, the nykštukai's kinds alone), then "What was carried out" (`bring` the four clues; he
  keeps them, so they do not fill the packs). `fort_mine_trade` done is what plan fort-raid means by "the mine is done".
* The cube stands on the husk of the stone in the crater, the cloth lies in the quarters' hoard with coins, the tally by the stores' cart, the wire on a draw-bench.
* "Sky-iron" is said nowhere: the metal is a "Lump of black iron" (to sell, two in the mine).
* The west end of the old face is kept free for the cord and the drawings of plan fort-masters.
* `cleared KEY` in a script works on indoor maps too.

## Play-test

* `vilkakalnis-mine`: from the mouth with a party of level 11. Is it hard and fair, with a rest or two? Is it plain that somebody bought here, and unclear who?
* Look for: the notched stick (stores), the wire (workshop), the hoard (quarters), the crater and its cube, a hollow wall, the shut gate.
* `vilkakalnis-mine.gate`: only the last fight, the mine-master and four of his before the gate.
* With the four things and no nykštukas left: the steward pays twice and says what he makes of them.
