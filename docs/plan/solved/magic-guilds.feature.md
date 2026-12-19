# Magic guilds: membership per character

Status: solved 2026-12-19 (play-tested by the user). Was: implemented 2026-12-19, waiting for the user's play-test. Was: draft 2026-12-17, size L, needs first: [village-shops](village-shops.feature.md).

## Idea

The user, 2026-12-17: guilds per magic school (Guild of Fire, Guild of Air, ...). Membership is per character: a member
may buy or learn the guild's spells, a non-member may not. Joining is cheap (about 50 gold): flavour, not a gate of
gold.

## Decisions (the user, 2026-12-19)

* The guild is the magic shop: its keeper sells its school's rune stones (books in Christian towns) to members only.
* One guild per school, each its own membership (50 gold).
* Memberships are sold by other villagers, never at the guild, never by walkers (they can be killed). Laumkiemis: the
  elder Vaidotas sells the Guild of Fire's, Butvilė the weaver the Guild of Air's (the agent's pick of the two).
* Laumkiemis gets two guild buildings, Fire and Air, each a new model.
* Self school guilds on both sides, the Baltic ones only in larger Baltic towns (none in Laumkiemis). No path rule
  yet: [path-hostility](../path-hostility.feature.draft.opus.md).

## Plan

* A membership is a knowledge row (knowledge.tsv, price 50) with a `guild` award (awards.tsv, a new kind after
  knowledge): the teacher pipeline sells it (`teaches guild_fire` in the seller's talk), worded "Join the Guild of
  Fire", "I can make you a member of the Guild of Fire for 50 gold.", "Eglė joins the Guild of Fire for 50 gold",
  "... is a member of the Guild of Fire already". The Awards page lists it under Guilds.
* shops.tsv gets a `guild` column (a guild award): `buy` refuses a non-member, "Eglė is not a member of the Guild of
  Fire", nothing paid. Fire guild: Ugnė, the fire keeper (normal fire rune stones); Air guild: Audrius, the wind
  reader (normal air rune stones); both buy and identify runes and books.
* Models (village.py): `guild_fire`, a log house with its gable to the front on a fieldstone plinth, a red sun disc,
  flame-topped door posts, a smoke louvre; its fire an `altar` before it. `guild_air`, a two-storey log tower with a
  gallery, chimes, a square shingled spire, a weather vane (vėtrungė) and a blue star over the door.
* Pagirys: the Guild of Fire east of the tavern by the grove track, the Guild of Air north-west of the elder's by
  the hill fort road, both doors to the yard.
* Unit tests: the guild column and its check, members-only buying, the join words, the sellers, the Awards order.

## Play-test

* `bin/game --play tests/play/magic-guilds.txt` (500 gold): first the Guild of Fire (east of the tavern) before
  anyone joins: Ugnė says only "Members only.", Leave is the one tile.
* The elder's door: select one character, talk to
  Vaidotas: "Join the Guild of Fire" (50 gold), its offer under his greeting; a second time says already a member.
* The Guild of Fire (east of the tavern, the fire altar before it): Trade; another character's buy is refused
  ("... is not a member of the Guild of Fire"), the member's buys a rune stone.
* Butvilė's house (south-east of the yard): Join the Guild of Air; the tower up the hill fort road sells to that member.
* The member's Awards page: a Guilds heading with the guild.

## Play-test feedback

### Round 1 (2026-12-19)

- [x] a guild must not sell or teach anything until a party member is a member, a non-member party sees Members only and can only leave (`admits`, shops.h; the building screen's keeper says only that, Leave only)
