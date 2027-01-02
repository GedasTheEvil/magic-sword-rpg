# Guild spell strength: what each town's guilds sell, and up to which rank

Status: draft 2027-01-02, size L, needs [rune-stones-self-expert](magic.rune-stones-self-expert.feature.draft.sonet.md), [rune-stones-master](magic.rune-stones-master.feature.draft.sonet.md) first.

## Idea

The user, 2027-01-02: each town's magic guilds have their own kind of ware and highest rank.

| Town | Rune stones | Spell books |
|---|---|---|
| Kernavė | fire, air, water, earth to master; body to expert | spirit, mind to expert; no body books here |
| Medvėgalis | fire, air, water, earth to grandmaster; body to master; spirit to expert | none |
| Belozersk | see below | see below |
| Ritterburg | none | fire to expert; air, water, earth to master; spirit, mind, body to grandmaster |

Belozersk: a random selection of guilds up to expert, and mind to master.

It replaces older rules: Kernavė's Earth, Spirit and Mind guilds at normal (the user, 2026-12-20), Kernavė's guilds selling
stones and books of every school, and the selling places in the three plans under Wares not there yet.

## Today (`content/tables/shops.tsv`)

* Kernavė: seven guilds; fire, air, water, body `rank` expert, earth, spirit, mind normal; each sells stones and books.
* Medvėgalis: the Guild of Earth alone (`hill_guild`, rank grandmaster, wares to expert).
* Belozersk: no guild. Ritterburg: no guild ("the Order keeps no guilds"); Ambrosius (`scriptorium`) sells every book up to
  master to anyone.

## Plan

The points below are the agent's proposals.

* **Kernavė**: `rank` of fire, air, water, earth to master, of spirit and mind to expert, body stays. Out of the stock: the
  elemental and body books, the spirit and mind stones. In: earth's expert stones, spirit's and mind's expert books.
* **Medvėgalis**: five new guilds beside Visvaldas': fire, air, water (grandmaster), body (master), spirit (expert); no mind.
  Each needs a house on the map (`decor guild_<school>`, the models are there), a door, a buildings.tsv, shops.tsv and npcs.tsv row,
  a keeper with a talk file and a portrait, and a membership seller among the villagers (never the keeper, never a walker).
  The memberships are the ones there are: one bought in Kernavė counts here.
* **Belozersk**: "random" read as a fixed pick made once, not a new roll in each game. The pick: water and spirit to expert
  (the water proving grounds are in this region), mind to master. Books, as in the Christian towns. Three houses, keepers and
  membership sellers as above; the keepers speak Slavic, one of them the Olden tongue too.
* **Ritterburg**: no guild houses; the ranks are Ambrosius' stock. Falling Fire, Sea of Flames and Burning Cloak go out of it, the
  rest stays. `rank` is for guilds only (`checkShops`), so a unit test holds his limits.
* **Ranks taught do not change**: `rank` only caps what a keeper may train; no `trains` line is added. Who teaches ranks:
  plan [rank-teachers-at-home](skills.rank-teachers-at-home.feature.draft.opus.md).
* Stock per week: normal 3 to 4 of each, expert 2, master 1, grandmaster 1. Soften Stone and Clear Mind stay unsold while
  nothing turns to stone or insane.
* Visvaldas keeps his rune sticks; the new guilds sell none (the charm shops do).
* Old saves: `bought` and `stock-week` lines of a ware a shop no longer has must load (test it).

### Wares not there yet

* Needed first: the self schools' expert stones (Medvėgalis' spirit, body in both towns; plan
  [rune-stones-self-expert](magic.rune-stones-self-expert.feature.draft.sonet.md)) and the master stones (plan
  [rune-stones-master](magic.rune-stones-master.feature.draft.sonet.md)).
* Grandmaster has no spell yet and does not block this plan: set the ranks now, and plan
  [magic-grandmaster](magic.magic-grandmaster.feature.draft.opus.md) adds its stones in Medvėgalis and its books at Ambrosius.
* Those three drafts name other sellers (Skaistė, Wendel, Kernavė's self-school guilds): the table above wins for the guilds.

### Tests and docs

* Unit tests: one table of town, school, kind and rank; every guild sells its kind alone, each sellable spell up to its
  rank, none above. Update `kernave_guilds_test.cpp`, `pagan_shops_test.cpp`, `order_shops_test.cpp`.
* `bin/mapcheck` clean on Medvėgalis and Belozersk.
* Docs: design/skills.md (Magic guilds), magic.md (Where spells come from, the shops), places.md, trade.md; where-is-x.md.

## Open questions (the user's)

* Kernavė's spirit and mind stones go, by the table. Mind stones would then be sold nowhere, and spirit's only in
  Medvėgalis. Meant so?
* Kernavė's elemental books go too: before Ritterburg, a party with letters but no rune lore could buy no elemental normal spell.
  Meant so?
* Wendel, the merchant in Kernavė, sells the master books of every school, fire and body too. He is no guild: left as he is?
  Without him the fire master books are sold nowhere.
* Ritterburg: Ambrosius alone, or real guilds after all?
* Belozersk: is a fixed pick right, and are books?

## Play-test

* `tests/play/guild-spell-strength.txt`: a member of every guild with gold in Kernavė, a variant start each for Medvėgalis,
  Belozersk and Ritterburg.
* Open Trade at each guild: stones or books as in the table, nothing above the rank.
* Medvėgalis and Belozersk: the new houses stand well, their doors open, a villager sells each membership.
* Ambrosius has no fire master book.
