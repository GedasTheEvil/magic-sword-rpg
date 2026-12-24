# Belozersk's market, tavern, smith and church

Status: solved 2026-12-24. Was: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [slavic-town](slavic-town.feature.md), [church-temple](church-temple.feature.md) first.

## Idea

Split from [slavic-town](slavic-town.feature.md) (2026-12-20): the town's trades.

## Plan

* Buildings (door screens): a market (furs, wax, honey: new trade goods as `items/misc.tsv` rows if needed), a
  tavern, a smith, the church (a priest; the services of plan church-temple).
* Keepers (`npcs.tsv`, talk files): Slavic, traders the Olden tongue too.
* Stock: the implementer's choice from existing items plus the trade goods.
* `bin/mapcheck` clean.

## Choices (the implementer's)

* Zavid's stores (izba south-east of the square): sable fur 80, fox fur 30, beeswax 12, honey 8 (new rows), potions,
  bottles, cloaks, boots, belts, knives; identifies for 20. Lyubava's tavern (north-east): meal 3, bed 8, disarm traps.
  Kuzma's forge (south-west): Kernavė's kind of arms, leather and fur armour, no plate or crossbow; repair 20 %,
  teaches axe and spear. The church (the kremlin's, five domes): Father Savva, heal and donate 50.
* Dobrava stays a walker (no shop); her greeting now points to Zavid's.
* No Sunday rest: no town's shop has one (only the coaches), so nothing new was made for it.
* Priest: bare-headed, long beard, black robe (no Orthodox headgear yet).

## Play-test

* `bin/game --play tests/play/slavic-shops.txt`: at Zavid's door (Space); buy a fox fur, sell it.
* Tavern (north-east izba of the square): buy food; More, rent a room.
* The church in the kremlin: heal the party (the weak and poisoned), donate.
* Kuzma's forge (south-west izba): buy, repair.
