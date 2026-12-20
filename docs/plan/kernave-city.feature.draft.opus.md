# Kernavė, the duke's city: the second region, north of Pagirys

Status: draft 2026-12-19, size L, needs [map-common](solved/map-common.tooling.md), [decor-tool](solved/decor-tool.tooling.md) first.

## Idea

The user, 2026-12-19: the duke's city lies north of Pagirys, a trip from Laumkiemis; its name is **Kernavė** (the
real older capital of the Baltic lands, a city under hill forts: real names are allowed, game-lore.md). The main
quest is here ([game-lore.md](../game-lore.md#the-invitation)): the party brings the duke's letter, and he sends it
on his errand (plan [dukes-errand](dukes-errand.feature.draft.opus.md)). Neutral ground on both paths: the oak and the
cross stand side by side.

## Plan

* Pagirys gets `edge north kernave 2` (2 travel days; the user, 2026-12-19) and a road from the village to the north edge (the
  river road along the Juodupis: `tools/map/terrain.py paint`, never region_gen again). Kernavė gets
  `edge south pagirys 2`. The travel itself exists (region edges, the travel prompt, the days on the clock).
* The region: first draft by `tools/map/region_gen.py kernave` once, then terrain.py. Layout (the user, 2026-12-19, after the real
  place): a wide river valley (the Neris-like river, our own name: Šventupė; the user, 2026-12-19) with a row of steep hill forts
  on its bank, the duke's hall on the highest (a timber castle in a palisade, a ramp road); the town in the valley at
  their foot: a market square, a wooden church and a sacred oak with a fire altar on opposite sides of it (freedom of
  faith, seen), the gate where the river road enters from the south. Bigger than Laumkiemis: 20 to 30 houses.
* Buildings (`buildings.tsv`, door screens): the duke's hall, a tavern and inn, a market (a general trader), a smith
  and armourer, a temple of the old gods (healing; the žynys who will teach rune lore, plan letters-runes), a church
  (a priest), seven magic guilds (below), a stable (the coach, below).
* The coach (the user, 2026-12-20): a stable in Kernavė and one in Laumkiemis (its `stable` decor by the south lane
  gets a door) sell a ride to the other's stable: fewer days than on foot (1 day, not 2), safe on the road (when
  road dangers come, the coach skips them), for gold (a default of 30 gold the party, tuned at the play-test). A
  building screen with a tile per route ("Coach to Kernavė: 1 day, 30 gold"); the ride takes the gold, moves the
  clock as edge travel does and puts the party at the other stable's door. Routes in the building data
  (`buildings.tsv`, a `coach REGION DAYS GOLD [...]` column), so later towns add theirs.
* The church and the temple (the user, 2026-12-20): a building screen with two services, the temple's the same (both
  faiths alike). Heal: the whole party's health and conditions back for gold (MM's temple; the price by building, a
  new `buildings.tsv` column; the first paid healing in the game). Donate: one donation at the building's fixed price
  (20 to 100 gold, plan reputation), gold from the purse and a thanks on the message line; it does nothing yet (plan
  reputation gives it its effect). Skills taught at the church: later, once the skills are refined.
* Magic guilds (the user, 2026-12-20), each its own house, keeper, `shops.tsv` row and membership seller (a villager,
  not a walker; design.md Magic guilds), with its highest rank: Fire expert, Air expert, Water expert, Earth normal,
  Body expert, Spirit normal, Mind normal. The rank: a new `shops.tsv` column `rank` (empty: normal), the highest
  rank the guild sells spells of and, once rank trainers come, teaches. Until plan magic-expert only normal spells
  exist: every guild sells its school's normal ones now; the expert stock comes with magic-expert.
* Kernavė serves both faiths (the user, 2026-12-20): its guilds sell rune stones and books of their school. New Baltic
  rune stones for the normal spirit, mind and body spells (`items/runes.tsv`; body has only First Aid's now), one
  look per school and rank (design.md Learning).
* People (`npcs.tsv`, Lithuanian-sounding names of our own; the user, 2026-12-19): the duke **Vytenis**; his steward Daugirdas
  (the gate and the hall's door); the gate guard; traders from abroad (a Germanic merchant, a Slavic fur trader: they
  speak the Olden tongue's basics, game-lore.md Tongues); a teacher of tongues (Germanic, Slavic; plan languages);
  townsfolk walkers. The duke's talk until plan dukes-errand: a greeting and topics (the invitation, the lands, the
  devil worshippers not yet: game-lore.md).
* The letter (the user, 2026-12-20): Daugirdas lets the party in to the duke only when it holds the letter (or has
  given it). The duke takes it: quest `answer_call` (quests.tsv, plan invitation-letter) done, reward 1000 experience,
  no gold; its `done` text the duke's thanks and a hint that he will have a task for such travellers. The errand
  itself (unlocked by this quest) is plan dukes-errand.
* Districts (the user, 2026-12-20): the duke's invitation has already drawn pagans, Germans and Slavs, and each
  people settled its own part of the town round the shared market square: a Baltic district (the biggest, under
  the hill forts, the sacred oak and fire altar, log houses, a smock mill), a Germanic district (the church,
  timber-framed houses, the Germanic merchant) and a Slavic district (the fur trader, Slavic log houses, the post
  mill). Townsfolk speak their district's tongue (npcs.tsv `speaks`; plan languages), traders and keepers the Olden
  tongue too; the guilds spread over the districts. The Germanic and Slavic house models are new here (design.md
  Buildings of the peoples) and reused by plans order-town and slavic-town.
* `bin/mapcheck`: no error, no warning; the loading screen names it.
* The map screen and cartography: Kernavė is a region like Pagirys (explored per region).

## Play-test

* Walk north from Laumkiemis on the river road to the edge: the travel prompt says Kernavė, 2 days; the clock moves.
* Kernavė: the gate, the three districts (houses of three peoples, a German who speaks only Germanic), the hall on the hill; Daugirdas lets the party in with the letter; the duke takes it:
  1000 experience each, the quest among the done ones in the log; take the coach back to Laumkiemis (1 day, 30 gold).
