# Dagger types: seven daggers, from the kitchen knife to the damask dagger

Status: solved 2026-12-31 (play-tested by the user). Was: implemented 2026-12-31, waiting for the user's play-test. Was: draft 2026-12-29, size M, needs [sword-types](sword-types.feature.md) first.

## Idea

The user, 2026-12-29: a range of daggers as the swords have (plan [sword-types](sword-types.feature.md)), from +0 to +12.

## Decided (the user)

* +0 kitchen knife, +2 hunting knife, +4 dagger; the best has +12.
* No relics among the basic weapons; they are in [relic-weapons](../relic-weapons.feature.draft.opus.md).
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The daggers

The agent's, open to change: the names above +4, looks, dice, recovery, values, shops. Damage 1d4, recovery 1.2 (today's dagger), picture 1 x 2 cells,
the long knife 1 x 3.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `kitchen_knife` | Kitchen knife | a thin blade worn hollow by the whetstone, a split wooden handle | 3 | start; treasure 0 |
| 2 | `hunting_knife` | Hunting knife | today's: one edge, a horn grip, a groove | 15 | today's shops, level 1 |
| 4 | `dagger` | Dagger | the current model | 40 | today's shops, level 2 |
| 6 | `long_knife` | Long knife | one straight edge, a clipped point, a bone grip with ring marks | 130 | Kęstas, Kuzma, level 4 |
| 8 | `misericord` | Misericord | a slim three-edged spike to go between plates, disc guard | 280 | Wendel, level 4 |
| 10 | `rondel_dagger` | Rondel dagger | round plates above and below the hand, a stiff bright blade | 520 | Wendel (1), level 5 |
| 12 | `damask_dagger` | Damask dagger | wavy pattern in the steel, a silver hilt with a garnet | 1100 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The ids `dagger` (+1 today) and `hunting_knife` (+2 today, stays)
  keep their place in old saves, shops and scenarios. The hunting knife's dice go from 1d3 to 1d4, its recovery from 1.1 to 1.2.
* **Start**: `skills.tsv` `start_item` of dagger becomes `kitchen_knife`: 1d4 +0 against today's 1d4 +1.
* **Models**: six `build_*` in `tools/blender/models/items.py`: five new ones and the hunting knife's, which has no game model (it is built in
  `paper_doll.py`, `built_weapon`; that branch goes). A short thing: the outline of blade and guard must tell them apart at 64 x 128 pixels.
* **Pictures**: `tools/weapon_render.py --skill dagger` (its help says what a new weapon needs first). Look at its sheet, and at each on the doll,
  in the off hand too.
* **The master thief** throws the `dagger` model (monsters.tsv, `missile`): it stays as it is.
* **Shops** (`shops.tsv`): as in the table; the damask one is never sold. The hunting knife stays with the traders who have it today.
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average blow, dice and bonus, and a second of recovery: kitchen knife 2.5, 2.1; dagger 6.5, 5.4; damask dagger 14.5, 12.1, the same a
  second as the best one-handed sword. Two damask daggers 29, 24.2, as two duke's swords, but from the expert rank on and not the
  master: run `tools/fight_sim.py` on that one.
* **Tests**: the ladder (0 to 12 by 2, value rising with attack); the start item; an expert holds any of them in the off hand; an old save's
  `dagger` and `hunting_knife` load. Tests that count on today's numbers change with them.
* **Docs**: design/items.md (the range), glossary (misericord, rondel dagger).

## Implemented (the agent's choices)

* **Rows, shops, dice** as in the table: all 1d4, recovery 1.2. Kęstas and Kuzma sell two long knives, Wendel two misericords and one
  rondel dagger. The dagger's value 25 becomes 40 (treasure level 2); price tests on it (shops_test, talk_options_test) follow.
* **Models**: `tools/blender/models/daggers.py` (six builders, taken in by items.py as maces.py is); the hunting knife's old branch in
  `paper_doll.py`'s `built_weapon` is gone. The knives are one-edged (`one_edged`: the spine straight, the long knife's clipped);
  the misericord a three-sided spike; the rondel's plates leant to the camera so they show round. All pictures 1 x 2, the long knife 1 x 3.
* **Balance** left as planned (`tools/weapon_range.py dagger`): kitchen knife 2.5 a blow, 2.1 a second; dagger 6.5, 5.4; damask 14.5,
  12.1, a pair 24.2. `tools/fight_sim.py bandit-lair`, the level 9 party of the old bandit-lair play script with Darius on Dagger expert 6,
  24 tries: kitchen knife and shield 23 won, a pair of kitchen knives, dagger, misericord, damask dagger and a damask pair 24; the
  captain's fight 11 s with the kitchen knife, 5 s with the damask pair.
* **Tests**: `tests/unit/dagger_types_test.cpp` (the ladder, the start item, the old ids, an expert's off hand, shops and finds);
  scenario `dagger-types` (deleted once solved: its rule is in dagger_types_test.cpp): the pack and a damask dagger in the off hand.

## Play-test

* `bin/game --play tests/play/dagger-types.txt`: Darius, an expert of Dagger, the dagger in hand and the other six in his pack. Each picture in the grid, on the doll and in its info box; a
  second one goes to the off hand.
* A new game with a fighter who picks Dagger: a kitchen knife in the pack.
* The shelves of Tautvydas, Wendel and Kuzma.
