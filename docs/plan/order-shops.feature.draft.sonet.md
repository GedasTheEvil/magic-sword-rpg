# Ritterburg's shops: church, bookseller, inn, merchant, armourer

Status: draft 2026-12-20, size M, needs [order-town](order-town.feature.md), [church-temple](solved/church-temple.feature.md) first.

## Idea

Split from [order-town](order-town.feature.md) (2026-12-20): the town's trades; spell books, the Christian way to learn spells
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

## Play-test

* Ritterburg: buy a spell book, heal at the church, trade with the merchant and the armourer.
