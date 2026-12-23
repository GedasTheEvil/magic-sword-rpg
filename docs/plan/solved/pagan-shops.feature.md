# Medvėgalis' shops and villagers

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [pagan-town](pagan-town.feature.md) first.

## Idea

Split from [pagan-town](pagan-town.feature.md) (2026-12-20): the everyday trades, as in Laumkiemis (plan village-shops).

## Plan

* Buildings (door screens on the houses pagan-town placed): a tavern, a trader, a smith; a Baltic magic shop with
  rune stones (the magic-guilds rules: its school(s) the implementer's choice, a membership seller among the
  villagers).
* Keepers and villagers (`npcs.tsv`, talk files): Baltic only, traders the Olden tongue too; villager walkers.
* Stock: the implementer's choice from existing items (a village's, as Laumkiemis').
* `bin/mapcheck` clean.

## As built

* Doors: the tavern (`hill_tavern`, Ringailė), the shingled house east of the green (`trader_house`, Rimtautas), the
  smithy (`hill_smithy`, Gailius), the Guild of Earth (`hill_guild`, Visvaldas) and a log house south-west of the green
  (`old_mother`, Gedvydė). The building ids leave out the town's name: the door hint is made from the id.
* The agent's choices: the school is Earth (design.md puts the earth proving grounds at Medvėgalis), so the guild
  model `guild_earth` took the western shingled house's place (one flower bed removed); rank normal; rune stones and
  rune sticks, no books; Gedvydė sells the membership. Stock and teaching: [design.md](../../design.md#trade). Meals 2
  gold, a bed 5 (the village tavern's; plan tavern-bed landed meanwhile). The smith teaches spear and mace.
* Walkers: Nomeda, Kantautas, Daumantas on Laumkiemis' models (`woman_basket_1`, `farmer_1`, `old_man_1`), no new
  model. Eight new portraits (`media/textures/npcs/medvegalis/`, villagers.py).
* Unit tests `pagan_shops_test.cpp`; scenarios `pagan-shops`, `-market`, `-smith`, `-join`, `-guild`, `-refused`,
  `-street`, each starting at its door with no walking. `bin/mapcheck` clean.

## Play-test

`bin/game --play tests/play/pagan-shops.txt` (on Medvėgalis' green, 1000 gold)

* Tavern (south-east): buy food at 2 gold a meal; a room for 5 is behind More. Trader (east) and smithy (west): Trade opens their shelves.
* The turf-roofed Guild of Earth (north-west): "Members only." until Gedvydė (south-west house) takes 50 gold; then
  its Trade sells Stone Skin and Tremor stones and sticks.
* Nomeda, Kantautas and Daumantas walk the green and the road; F talks to them, (they speak only Baltic).
