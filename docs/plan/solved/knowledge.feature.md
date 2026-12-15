# Knowledge: things a character knows, bought for gold, no skill points, listed as awards

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-14, size M, needs first: [awards-page](awards-page.feature.md),
[village-npcs](village-npcs.feature.md).

## Idea

From the user (2026-12-14): something new to MM6-8. Some abilities make no sense as skills that eat skill points:
speaking a language, reading, reading maps. In the Baltic lands of the time few could read; a tongue is learned from
someone who speaks it. Such an ability is a **knowledge**: a character has it or not, no level, no rank; it is learned
from a teacher for gold and nothing else, and it shows on the Awards page, not the Skills page.

The first knowledges (each its own draft for what it unlocks):

| Knowledge | Unlocks | Draft |
|---|---|---|
| Baltic | talk with the tribes' people; the party starts with it | [languages](../languages.feature.draft.opus.md) |
| Slavic | talk with the Slavic lands' people (east, south) | languages |
| Germanic | talk with the Order's people | languages |
| Latin | talk with the clergy; read Latin books (with letters) | languages, [letters-runes](../letters-runes.feature.draft.opus.md) |
| letters (reading) | Christian books, scrolls, spell books | [letters-runes](../letters-runes.feature.draft.opus.md) |
| rune lore | Baltic "books": rune staves, carved signs, painted cloths | letters-runes |
| cartography | the world map | [cartography](../cartography.feature.draft.opus.md) |

## Plan

* Table `content/tables/knowledge.tsv`: id, name, price in gold, the right-click text, `start` (yes: a new party has it: Baltic). Each knowledge is also an award row (kind knowledge, plan awards-page).
* **Party-wide** (the user, 2026-12-14): a knowledge belongs to the party, not to a character; learned once, paid
  once. `Party::knowledge` (a set of ids). Rules (GL-free): `knows(party, id)`; `learn(party, id)`: costs the price
  from the party purse, refused with a reason (already known, not enough gold). No skill points, no class limit, no
  trainer rank.
* Teachers: a resident (plan village-npcs) has a `teaches ID` line; their dialog shows "Learn X: N gold" (the party learns). A teacher speaks the party's tongue, or the lesson
  is impossible (languages: Germanic is taught outside the Order's towns).
* Creation: `start` knowledges given at Accept (plan party-create's rule site, `giveStartingItems`'s neighbour).
* Play-script / scenario command `know ID` (tests and play scripts).
* Unit tests: start knowledge given, learn costs and grants, refusals, a second learn refused.
* docs: design.md Party (a Knowledge paragraph: decided 2026-12-14), glossary (row exists), testing.md (the command).

## Decisions (user, 2026-12-14)

* Prices: 100 to 500 gold to start (table data, balanced later if needed); cartography and letters dearer than a
  tongue.

## Implemented

* `knowledge.tsv` has id, price and start only: the name and the right-click text stay in the award row (no second
  copy); `loadPartyTables` checks both ways (each knowledge row its award row, each knowledge award its row). Slavic,
  Germanic and Latin got their award rows.
* The teacher's `teaches ID` line is in their talk file (`content/talk/`); Eitvilas the hunter (the tavern) teaches
  cartography. His offer shows under the greeting, a "Learn Cartography" tile before Leave.
* Scenario commands `know ID` and `gold N` (the play-test needs gold); scenario `tests/scenarios/solved/knowledge.txt`.
* The teacher's tongue (no lesson without a shared tongue) waits for plan languages.

## Play-test

* `bin/game --play tests/play/knowledge.txt` (at the tavern's door, 600 gold): every character's Awards page lists
  Baltic tongue.
* F, click Eitvilas: "I can teach you Cartography for 500 gold."; Learn Cartography: gold 600 to 100, on every
  character's Awards page.
* Learn Cartography again: refused, the message line says the party knows it already.
