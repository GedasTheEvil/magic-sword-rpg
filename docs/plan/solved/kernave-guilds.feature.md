# Kernavė's seven magic guilds, with a highest rank

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs [kernave-districts](kernave-districts.feature.md), [guild-houses](guild-houses.feature.md), [self-runes](self-runes.feature.md) first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). The user, 2026-12-20: Kernavė has seven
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

## As built

* Fire west of the temple, Spirit and Air between the Baltic and the Germanic district, Earth and Mind behind the drill
  hall, Water south of the east road, Body by the river road. Fire and Air have building rows of their own
  (`kernave_fire_guild`, `kernave_air_guild`); the memberships are the same as Laumkiemis'.
* Rank trainers are in already, so the expert guilds teach the expert rank now. The expert spells wait for magic-expert.
* Laumkiemis' two guilds are `expert` in the `rank` column too: their keepers train it.

## Play-test

* `bin/game --play tests/play/kernave-guilds.txt`, F: Milena sells the memberships of Water and Mind to the selected
  character. The other sellers: Daugirdas (Fire, Air), Skirgaudas (Earth, Spirit), Father Dietmar (Body).
* `bin/game --play tests/play/kernave-guilds.water.txt`, F: Rusnė; the Sorcerer (4) buys a rune stone and a book, and
  becomes an expert for 500.
* Walk the town: seven guild houses, each fits its place; a guild without a member says "Members only.".
