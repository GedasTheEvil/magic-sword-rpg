# Rune stones for the normal spirit, mind and body spells

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size S, prio high, needs nothing first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). Rune stones exist for fire, air, water,
earth and body's First Aid only; Kernavė's self-school guilds sell rune stones too (the user, 2026-12-20).

## Plan

* `items/runes.tsv`: rune stones for See Life, Bless, Turn Undead, Steady Mind, Mind Blast, Strong Mind, Cure
  Weakness and Heal, valued as their books (`items/books.tsv`).
* One look per school and rank (design.md Learning): new pictures `rune_spirit_normal`, `rune_mind_normal` (made as
  the existing rune pictures are); body's reuse `rune_body_normal`.
* design.md Learning: rune stones for every school.

## Play-test

* `bin/game --play tests/play/self-runes.txt`: Bruno's screen, a Bless, a Steady Mind and a Heal rune stone in his grid.
* Drop each on his paper doll: "learns ..." on the message line, the stone used up.
* C: the spells are in the spellbook, under spirit, mind and body. The spirit stone shows its school's sign, the mind
  stone its own; the right-click shows the signs.
