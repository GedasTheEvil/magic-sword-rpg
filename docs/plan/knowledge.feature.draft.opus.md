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
| the Baltic tongue (working name; Lithuanian-like) | talk with the villagers; every character starts with it | [languages](languages.feature.draft.opus.md) |
| the Order's tongue (German-like) | talk with the Order's people | languages |
| letters (reading) | Christian books, scrolls, spell books | [letters-runes](letters-runes.feature.draft.opus.md) |
| rune lore | Baltic "books": rune staves, carved signs, painted cloths | letters-runes |
| cartography | the world map | [cartography](cartography.feature.draft.opus.md) |

## Plan

* Table `content/tables/knowledge.tsv`: id, name, price in gold, the right-click text, `start` (yes: every new
  character has it: the Baltic tongue). Each knowledge is also an award row (kind knowledge, plan awards-page).
* Rules (GL-free): `knows(character, id)`; `partyKnows(party, id)` (any member: the one who speaks translates, the
  one who reads reads aloud); `learn(character, id, purse)`: costs the price from the party purse, refused with a
  reason (already known, not enough gold). No skill points, no class limit, no trainer rank.
* Teachers: a resident (plan village-npcs) has a `teaches ID` line; their dialog shows "Learn X: N gold" per
  character as MM's trainers do (the selected character learns). A teacher speaks the party's tongue, or the lesson
  is impossible (languages: the Order's tongue is taught outside the Order's town).
* Creation: `start` knowledges given at Accept (plan party-create's rule site, `giveStartingItems`'s neighbour).
* Play-script / scenario command `know CHAR ID` (tests and play scripts).
* Unit tests: start knowledge given, learn costs and grants, refusals, `partyKnows` any member.
* docs: design.md Party (a Knowledge paragraph: decided 2026-12-14), glossary (row exists), testing.md (the command).

## Open points (implementer's choice unless the user says; warn when reporting)

* Per character or party-wide: proposed per character, paid per character (MM's skills, the Awards page is per
  character), checks by `partyKnows`. Party-wide would be simpler and cheaper; ask the user if unsure.
* Prices: table data; a first guess 100 to 500 gold, cartography and letters dearer than a tongue.

## Play-test

* `bin/game --play tests/play/knowledge.txt` (the village, a teacher of cartography, gold in the purse): every
  character's Awards page lists the Baltic tongue; talk to the teacher, learn cartography for one character: the gold
  drops, it shows on that character's Awards page only; learn again: refused, the message line says why.
