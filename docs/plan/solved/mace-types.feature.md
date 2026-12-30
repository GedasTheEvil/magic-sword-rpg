# Mace types: nine maces, from the crude mace to the bulava

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-29, size M, needs [sword-types](sword-types.feature.md) first.

## Idea

The user, 2026-12-29: a range of maces as the swords have (plan [sword-types](sword-types.feature.md)), from a "rock on a stick" (the crude mace)
to hammers, flails, morning stars and buzdygans.

## Decided (the user)

* Maces are one-handed only: no two-handed range.
* +0 is the crude mace, a rock on a stick.
* No relics among the basic weapons (they are in [relic-weapons](../relic-weapons.feature.draft.opus.md)).
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The maces

The agent's, open to change: the last two rows, looks, steps of 2 (the swords'), dice, values, shops; the rest of the list the user has seen.
Damage 1d6, recovery 1.6 (as today), picture 1 x 3 cells, the flail and the hammer 2 wide.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `crude_mace` | Crude mace | today's mace model: a stone bound with straps on a stick | 4 | start; treasure 0 |
| 2 | `club` | Club | the current model | 15 | village and town smiths, level 1 |
| 4 | `mace` | Iron mace | a plain round iron head, an ash shaft | 50 | today's five shops, level 2 |
| 6 | `war_hammer` | War hammer | a square face, a back spike, langets down the shaft | 160 | Kęstas, Kuzma, Wendel, level 4 |
| 8 | `flail` | Flail | an iron ball on a short chain, a banded grip | 310 | Wendel, level 5 |
| 10 | `morning_star` | Morning star | a spiked ball fixed on the shaft | 520 | Kęstas (1), Wendel (1), level 5 |
| 12 | `buzdygan` | Buzdygan | six steel flanges, a steel shaft, a corded grip | 850 | Kuzma (1), level 6 |
| 14 | `knights_mace` | Knight's mace | long gothic flanges pierced with crosses, a hand guard | 1400 | loot, level 6 |
| 16 | `bulava` | Hetman's bulava | a gilded round head set with garnets, silver bands | 2300 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The ids `mace` and `club` stay (old saves, shops, scenarios) with the
  numbers above. The mace's dice go from 1d6+1 to 1d6, for the bonus is damage now; the club's from 1d4 to 1d6.
* **The model**: today's `mace` model is a stone head, though its text says iron. The row `crude_mace` takes it (its `model` column), and the row
  `mace` gets a new one, `iron_mace`.
* **Start**: `skills.tsv` `start_item` of mace becomes `crude_mace`: 1d6 against today's 1d6+1, a point less.
* **Models**: seven new `build_*` in `tools/blender/models/items.py`. The flail in the hand: the chain hangs over the shaft's top
  to one side, a still picture, no motion.
* **Pictures**: `tools/weapon_render.py --skill mace` (its help says what a new weapon needs first). Look at its sheet, and at each on the doll.
* **No rules of their own**: a flail or a hammer is a mace like the others. The skill brings the armour piercing and the stun.
* **Shops** (`shops.tsv`): as in the table; the loot-only ones are never sold. Check that each shelf still fits (16 x 9 cells).
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average blow, dice and bonus, and a second of recovery: crude 3.5, 2.2; iron mace 7.5, 4.7; bulava 19.5, 12.2, the same a second as the best
  one-handed sword. Stun and piercing come on top, two-handed ones and a second one in the off hand do not. Run `tools/fight_sim.py`
  with the lowest, a middle and the highest.
* **Tests**: the ladder (0 to 16 by 2, value rising with attack, none two-handed); the start item; an old save's `mace` and `club`
  load. Tests that count on today's numbers change with them (`shops_test`: the club's price of 1 gold).
* **Docs**: design/items.md (the range), glossary (buzdygan, bulava, flail).

## Implemented (the agent's choices)

* **Rows, shops, dice** as in the table. The club keeps its model and text; the iron mace is `mace` with the new `iron_mace` model,
  the crude mace the old stone-headed `mace` model. The fort's smith sells the iron mace only, as before.
* **Models**: `tools/blender/models/maces.py` (seven builders, taken in by items.py as swords.py is). The flanges are half a metal,
  else they mirror the dark room face on. All pictures 1 x 3, the war hammer and the flail 2 x 3.
* **Balance** left as planned: crude 3.5 a blow, 2.2 a second; iron mace 7.5, 4.7; bulava 19.5, 12.2 (`tools/weapon_range.py mace`).
  `tools/fight_sim.py bandit-lair`, the level 9 party of the old bandit-lair play script with Darius on Mace expert 6, 24 tries:
  crude mace, morning star and bulava 24 won, his bronze sword 22. Rūta and Bruno there carry `mace`: from 1d6+1 to the iron mace's 1d6 +4.
* **Tests**: `tests/unit/mace_types_test.cpp` (the ladder, one-handed, the start item, the old ids, shops and finds); the club's
  1-gold price and fee in shops_test and repair_test now on the crude mace. Scenario `mace-types` (deleted once solved: its rules are in mace_types_test.cpp): the pack,
  the doll beside the shield, Tautvydas's shelf.

## Play-test

* `bin/game --play tests/play/mace-types.txt`: Darius, a master of Mace with a shield, the iron mace in hand and the other eight in his pack. Each picture in the grid, on the doll and in its
  info box; the shield stays on beside each.
* A new game with a fighter who picks Mace: a crude mace in the pack.
* The shelves of Tautvydas, Wendel and Kuzma.
