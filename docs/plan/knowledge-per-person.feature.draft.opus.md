# Knowledge per character, starting knowledge by homeland

Status: draft 2026-12-17, size M, needs first: [class-homelands](class-homelands.feature.draft.opus.md).

## Idea

The user, 2026-12-17: knowledge (tongues, letters, rune lore, cartography) becomes per character, MM3-5's way, no
longer party-wide ([knowledge](solved/knowledge.feature.md)). At least one conscious member must know it for the party
to use it. Rune lore is Baltic; reading (letters) is reading Latin for now (books in a region's tongue maybe later).

## Plan

* `Character` keeps its knowledge; `knows(party, id)` becomes "a conscious member knows it", plus `knows(character,
  id)`. Conscious: not unconscious, dead, stoned or paralysed (agent's default).
* A new tongue, **the Olden tongue** (id `olden`, placeholder name; the user, 2026-12-17): the ancients' common
  tongue, which every character speaks from birth (how a mixed party talks), never taught; listed on Awards.
* Starting knowledge by homeland (the character's, [class-homelands](class-homelands.feature.draft.opus.md)), the
  user 2026-12-17: Baltic: the Baltic tongue and rune lore; Germanic: the Germanic tongue and letters; Slavic: the
  Slavic tongue. Data, not code (a table or `knowledge.tsv` column). No Balt in the party: no Baltic, so the first
  village's people are not understood (plan [languages](languages.feature.draft.opus.md) has the path teacher).
* Prices (the user, 2026-12-17): tongues 100 to 300 (Baltic 100, Slavic 150, Germanic 200, Latin 300), the others as
  `knowledge.tsv` has them. The party starts with 200 gold (enough for one tongue).
* A teacher teaches one character (the dialog asks who, or the selected one), the price per character. A second time for the same character: refused, as today.
* Learning a spell from a book or rune stone: the learner needs letters / rune lore themself (one reader is not
  enough; agent's default). Gating talk (tongues) and maps (cartography): any conscious member.
* The Awards page lists the character's own knowledge only.
* Update design.md (Knowledge), the drafts [languages](languages.feature.draft.opus.md) and
  [letters-runes](letters-runes.feature.draft.opus.md) (party-wide wording), glossary row knowledge.
* Unit tests: per-character knowing, the conscious rule, starting knowledge per homeland, teaching one character.

## Play-test

* `bin/game`: the default party; every Awards page lists the Olden tongue, the Missionary's Germanic and letters, the
  Sorcerer's Baltic and rune lore; the purse holds 200 gold.
* Learn cartography from Eitvilas: only the chosen character lists it; the world map still opens.
