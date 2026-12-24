# Work for Repair and Identify item

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size S, needs nothing first.

## Idea

Found by the skill audit ([skills-audit.md](../../skills-audit.md)). Only the ooze breaks gear, and no map of the game has
an ooze: Repair, the smiths' mending and the Tempering oil have nothing to do. Enchantments are six rows, all of
treasure level 1 or 2: 13 of the 19 effects have no row, and Identify item at level 2 knows every one. May be
implemented without the user; numbers open to change.

## Plan

* `monsters.tsv` `break` (percent a hit that lands): drowned_walker 4, withered_keeper 6, bear_old 8, order_guard 5,
  leitis_guard 5, ooze 10 as now. Beasts else none (design.md Items, Broken items).
* `enchantments.tsv`, new rows. Names our own. `levels` drives the difficulty (its lowest) and the find.

| id | name | applies | effect | amount | levels | price_factor |
|---|---|---|---|---|---|---|
| of_wit | of Wit | any | intellect | 1d5 | 1-4 | 1.5 |
| of_heart | of the Heart | any | personality | 1d5 | 1-4 | 1.5 |
| of_oak | of Oak | any | endurance | 1d5 | 1-4 | 1.5 |
| of_the_eye | of the Eye | any | accuracy | 1d5 | 1-4 | 1.5 |
| of_the_hare | of the Hare | any | speed | 1d5 | 1-4 | 1.5 |
| of_the_well | of the Well | any | spell_points | 2d5 | 1-5 | 1.5 |
| of_the_bull | of the Bull | any | might | 2d5+5 | 3-6 | 3 |
| of_the_owl | of the Owl | any | intellect | 2d5+5 | 3-6 | 3 |
| of_the_elder | of the Elder | any | personality | 2d5+5 | 3-6 | 3 |
| of_the_lynx | of the Lynx | any | accuracy | 2d5+5 | 3-6 | 3 |
| of_stone_walls | of Stone Walls | worn | armour | 2d4+5 | 4-6 | 4 |
| of_wind_ward | of the Wind Ward | worn | resist_air | 2d5+5 | 2-6 | 1.5 |
| of_water_ward | of the Water Ward | worn | resist_water | 2d5+5 | 2-6 | 1.5 |
| of_earth_ward | of the Earth Ward | worn | resist_earth | 2d5+5 | 2-6 | 1.5 |
| of_adder_ward | of the Adder Ward | worn | resist_poison | 2d5+5 | 2-6 | 1.5 |
| of_flesh_ward | of the Flesh Ward | worn | resist_body | 2d5+5 | 2-6 | 1.5 |
| of_storm | of the Storm | weapon | damage_air | 1d6 | 2-6 | 2 |
| of_the_stone | of the Stone | weapon | damage_earth | 1d6 | 2-6 | 2 |

* Skaistė's six enchanted pieces are rolled from this table (`shops.cpp`, by the party's names): in an old save her
  stock changes once. Nothing bought is lost; say so in the plan's report.
* Ids are saved with items: never rename the old six.
* design.md Items: the enchantments, who breaks gear.

## Unit tests

`tests/unit/tables_test.cpp` (or item_test): every `Effect` has at least one row; every one of `break`'s monsters but the
ooze stands on a shipped map or guards a town; `rollLoot` at levels 1 to 4 finds the new ones; an old item key reads back.

## As built

* The table and the `break` values as above. `break` is the blow's alone: since monster-spells a shot or a spell has
  its own `shot_break`, left as it was (only the ooze's). So stand close to a walker or a keeper.
* Skaistė's six enchanted pieces are rolled from the grown table (levels 1 to 3, the great forms of level 3 among
  them): in an old save her stock changes once; nothing bought is lost.
* The ooze now stands in Medvėgalis' bog (plan monster-spells), so the test asks it of every breaker, no exception.
* Not scripted: a piece breaking in the bog fight (a 4 % roll per hit; the rule's own tests cover breaking).

## Play-test

* `bin/game --play tests/play/repair-identify-in-use.txt`: key 2, I, right-click the three rings: Rūta names them; wear
  one, its bonus counts.
* Key 1, right-click the red sword: Darius mends it. Stand close to the bog walker and let it strike for a while: a piece breaks; a right-click
  mends it.
