# Knowledge per character, starting knowledge by homeland

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs first: [class-homelands](class-homelands.feature.md).

## Idea

The user, 2026-12-17: knowledge (tongues, letters, rune lore, cartography) becomes per character, MM3-5's way, no
longer party-wide ([knowledge](knowledge.feature.md)). At least one conscious member must know it for the party
to use it. Rune lore is Baltic; reading (letters) is reading Latin for now (books in a region's tongue maybe later).

## Plan

* `Character` keeps its knowledge; `knows(party, id)` becomes "a conscious member knows it", plus `knows(character,
  id)`. Conscious: not unconscious, dead, stoned or paralysed (agent's default).
* A new tongue, **the Olden tongue** (id `olden`, placeholder name; the user, 2026-12-17): the ancients' common
  tongue, which every character speaks from birth (how a mixed party talks), never taught; listed on Awards.
* Starting knowledge by homeland (the character's, [class-homelands](class-homelands.feature.md)), the
  user 2026-12-17: Baltic: the Baltic tongue and rune lore; Germanic: the Germanic tongue and letters; Slavic: the
  Slavic tongue. Data, not code (a table or `knowledge.tsv` column). No Balt in the party: no Baltic, so the first
  village's people are not understood (plan [languages](../languages.feature.draft.opus.md) has the path teacher).
* Prices (the user, 2026-12-17): tongues 100 to 300 (Baltic 100, Slavic 150, Germanic 200, Latin 300), the others as
  `knowledge.tsv` has them. The party starts with 200 gold (enough for one tongue).
* A teacher teaches one character (the dialog asks who, or the selected one), the price per character. A second time for the same character: refused, as today.
* Learning a spell from a book or rune stone: the learner needs letters / rune lore themself (one reader is not
  enough; agent's default). Gating talk (tongues) and maps (cartography): any conscious member.
* The Awards page lists the character's own knowledge only.
* Update design.md (Knowledge), the drafts [languages](../languages.feature.draft.opus.md) and
  [letters-runes](../letters-runes.feature.draft.opus.md) (party-wide wording), glossary row knowledge.
* Unit tests: per-character knowing, the conscious rule, starting knowledge per homeland, teaching one character.

## Done

* The knowledge is a character's award (`Character::awards`; `Party::knowledge` gone): `grant`, `has`, `awardsOf`
  per character. `knows(character, id)`; `knows(party, id)`: a conscious member's (`conscious`, character.h:
  not unconscious, dead, stoned or paralysed). The calendar's exact time follows it.
* `knowledge.tsv`'s `start`: homelands or `all` (`KnowledgeRow::start` by Homeland); `olden` (all), `baltic` and
  `rune_lore` (baltic), `germanic` and `letters` (germanic), `slavic` (slavic). `createCharacter` gives them; the
  Olden tongue's award row; prices Baltic 100, Slavic 150, Germanic 200, Latin 300.
* `START_GOLD` 200: the default party and the creation screen's Accept.
* A teacher teaches the selected character (`learn(tables, party, member, id)`), the price each time; "Eglė learns
  Cartography for 500 gold", "Eglė knows Cartography already". The scenario command `know ID` gives every member
  (one member: `award N ID`).
* Spell learning from books and rune stones is not gated yet: that check belongs to plan
  [letters-runes](../letters-runes.feature.draft.opus.md), which now says the learner's own knowledge counts (and notes
  the open point of the starting spell books). Talk (languages) and maps (cartography) use `knows(party, id)` when
  they come.
* Docs: design.md Knowledge, glossary rows knowledge and award, where-is-x, testing.md (`know`, `award`); the drafts
  languages, letters-runes and foraging-knowledge reworded.
* Unit tests (knowledge_test): start knowledge per homeland (default party and a made Hunter), the conscious rule,
  learning by one character, the start column's parsing; awards_test per character.

## Play-test

`bin/game --play tests/play/knowledge-per-person.txt` (the tavern's door, 700 gold):

* I, then A on each character: Darius, Rūta and Eglė list Olden tongue, Baltic tongue, Rune lore; Bruno Olden tongue,
  Germanic tongue, Letters.
* Select Eglė (4), go in, learn Cartography from Eitvilas: "Eglė learns Cartography for 500 gold"; only her Awards
  page lists it. Learn it again with Eglė: refused; select Darius and learn it: 200 gold left is too little (refused).
* `bin/game` with the creation screen's Accept: the purse shows 200 gold.
