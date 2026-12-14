# Knowledge: things a character knows, bought for gold, no skill points, listed as awards

Status: draft 2026-12-14, size M, needs first: [awards-page](awards-page.feature.draft.opus.md),
[village-npcs](village-npcs.feature.draft.opus.md).

## Idea

From the user (2026-12-14): something new to MM6-8. Some abilities make no sense as skills that eat skill points:
speaking a language, reading, reading maps. In the Baltic lands of the time few could read; a tongue is learned from
someone who speaks it. Such an ability is a **knowledge**: a character has it or not, no level, no rank; it is learned
from a teacher for gold and nothing else, and it shows on the Awards page, not the Skills page.

The first knowledges (each its own draft for what it unlocks):

| Knowledge | Unlocks | Draft |
|---|---|---|
| Baltic | talk with the tribes' people; the party starts with it | [languages](languages.feature.draft.opus.md) |
| Slavic | talk with the Slavic lands' people (east, south) | languages |
| Germanic | talk with the Order's people | languages |
| Latin | talk with the clergy; read Latin books (with letters) | languages, [letters-runes](letters-runes.feature.draft.opus.md) |
| letters (reading) | Christian books, scrolls, spell books | [letters-runes](letters-runes.feature.draft.opus.md) |
| rune lore | Baltic "books": rune staves, carved signs, painted cloths | letters-runes |
| cartography | the world map | [cartography](cartography.feature.draft.opus.md) |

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

## Open points (implementer's choice unless the user says; warn when reporting)


* Prices: table data; a first guess 100 to 500 gold, cartography and letters dearer than a tongue.

## Play-test

* `bin/game --play tests/play/knowledge.txt` (the village, a teacher of cartography, gold in the purse): every
  character's Awards page lists Baltic; talk to the teacher, learn cartography: the gold drops once, it shows on every
  character's Awards page; learn again: refused, the message line says why.
