# Kernavė's seven magic guilds, with a highest rank

Status: draft 2026-12-20, size M, prio medium, needs [kernave-districts](kernave-districts.feature.draft.opus.md), [guild-houses](guild-houses.feature.draft.opus.md), [self-runes](self-runes.feature.draft.opus.md) first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: Kernavė has seven
guilds, each with a highest rank, and as it serves both faiths, its guilds sell rune stones and books.

## Plan

* Guilds (design.md Magic guilds), each its house (Fire and Air's existing models, the rest from plan
  guild-houses), keeper, `shops.tsv` row and membership seller (a villager, not a walker), spread over the districts,
  with its highest rank: Fire expert, Air expert, Water expert, Earth normal, Body expert, Spirit normal, Mind normal.
* The rank: a new `shops.tsv` column `rank` (empty: normal), the highest rank the guild sells spells of and, once
  rank trainers come, teaches. Until plan magic-expert only normal spells exist: every guild sells its school's
  normal ones now; the expert stock comes with magic-expert.
* Stock: rune stones and books of the school (self schools' rune stones from plan self-runes).
* Unit tests: the rank column read, a non-member refused as in Laumkiemis.

## Play-test

* Kernavė: join a guild at its membership seller, buy a rune stone and a book at its house; seven guilds.
