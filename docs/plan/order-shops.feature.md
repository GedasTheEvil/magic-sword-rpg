# Ritterburg's shops: church, bookseller, inn, merchant, armourer

Status: implemented 2026-12-23, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs [order-town](solved/order-town.feature.md), [church-temple](solved/church-temple.feature.md) first.

## Idea

Split from [order-town](solved/order-town.feature.md) (2026-12-20): the town's trades; spell books, the Christian way to learn spells
(design.md Magic).

## Plan

* Buildings (door screens): the church (a priest; the services of plan church-temple; letters later, plan
  letters-runes), a scriptorium or bookseller (spell books of the elemental and self schools, normal rank; a guild's
  rules or not: the implementer's choice within design.md Magic guilds), an inn, a merchant, an armourer.
* Keepers (`npcs.tsv`, talk files): Germanic, traders the Olden tongue too.
* Stock: the implementer's choice from existing items, the armourer the best armour so far.
* `bin/mapcheck` clean.

* The armourer sells crossbows and teaches the skill, the only place that does (the user, 2026-12-22), once plan
  [crossbow-skill](solved/crossbow-skill.feature.md) is in.

* Their places: the church's door at 312.1 243; the houses on the square and the main street (a `door` line 3.9 m in front of a
  house's middle; region.map's head).

## As built (2026-12-23)

Choices (the agent's, each a table row, easy to change):

* The church (`brick_church`, door 312.1 243): Father Gerold, a parish priest, not the prior; Germanic and Latin. Heal 50,
  donation 50 (as Kernavė's); teaches merchant, meditation, learning, identify item. No letters yet.
* The scriptorium (`scriptorium`): Ambrosius, a lay scrivener. All 20 normal spell books, two of each, at their value,
  to anyone (no guild in the Order's town); buys and identifies books and scrolls (15). No restock, as every shop.
* The inn (`crossed_keys`, "The Crossed Keys"): Kunigunde; meal 3, bed 8 (as Kernavė's inn); disarm traps. The bed
  tile is on the talk's second page.
* The merchant (`merchant_store`): Dieter; potions, bottles, cloaks, boots, belts, gloves, rings, an amulet, whetstones,
  prayer books; identify 25; teaches identify item.
* The armourer (`armoury`): Master Reinhold; 4 crossbows, 2 steel crossbows, 1 knight's plate, 2 plate armours, helms,
  shields, gloves, boots; buys armour and bows; identify and repair 20. His lessons follow his stock: crossbow, heavy
  armour, shield. No talk topics, so that Trade stays on the first page. The leitis gear is not sold (the duke's gift).
* Keepers who trade speak Germanic and the Olden tongue. No shop rests on the seventh day (none does anywhere).
* The doors were named after the building ids on the message line; since plan [door-prompt-names](solved/door-prompt-names.bug.md) by their names.

## Play-test

`bin/game --play tests/play/order-shops.txt`

* Space at the church's door: Father Gerold heals the weak and the poisoned for 50 gold.
* The armoury (square, north side, west): learn Crossbow, buy one; the writing room (east of it): buy a spell book.
* Dieter's store (square, south side): buy a potion, sell the gem ring.
* The Crossed Keys (main street, south of the square, west side): food, and More, then a room for 8 gold.
