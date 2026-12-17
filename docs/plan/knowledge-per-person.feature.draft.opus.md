# Knowledge per character, starting knowledge by homeland

Status: draft 2026-12-17, size M, needs first: [class-homelands](class-homelands.feature.draft.opus.md).

## Idea

The user, 2026-12-17: knowledge (tongues, letters, rune lore, cartography) becomes per character, MM3-5's way, no
longer party-wide ([knowledge](solved/knowledge.feature.md)). At least one conscious member must know it for the party
to use it. Rune lore is Baltic; reading (letters) is reading Latin for now (books in a region's tongue maybe later).

## Plan

* `Character` keeps its knowledge; `knows(party, id)` becomes "a conscious member knows it", plus `knows(character,
  id)`. Conscious: not unconscious, dead, stoned or paralysed (agent's default).
* Starting knowledge by homeland (the character's, [class-homelands](class-homelands.feature.draft.opus.md)): every
  member speaks Baltic (the party's shared tongue; the missionary learned it to preach); Baltic: rune lore; Germanic:
  the Germanic tongue and letters; Slavic: the Slavic tongue. Data, not code (a table or `knowledge.tsv` column).
  Note: a party with a Missionary speaks Germanic from the start, so plan
  [languages](languages.feature.draft.opus.md)' "find an interpreter" is for parties without one.
* A teacher teaches one character (the dialog asks who, or the selected one), the price per character; prices stay
  as `knowledge.tsv` has them. A second time for the same character: refused, as today.
* Learning a spell from a book or rune stone: the learner needs letters / rune lore themself (one reader is not
  enough; agent's default). Gating talk (tongues) and maps (cartography): any conscious member.
* The Awards page lists the character's own knowledge only.
* Update design.md (Knowledge), the drafts [languages](languages.feature.draft.opus.md) and
  [letters-runes](letters-runes.feature.draft.opus.md) (party-wide wording), glossary row knowledge.
* Unit tests: per-character knowing, the conscious rule, starting knowledge per homeland, teaching one character.

## Play-test

* `bin/game`: the default party; the Missionary's Awards list Germanic and letters, the Sorcerer's rune lore.
* Learn cartography from Eitvilas: only the chosen character lists it; the world map still opens.
