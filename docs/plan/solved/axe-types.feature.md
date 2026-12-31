# Axe types: nine axes, eight two-handed axes, halberds and poleaxes among them

Status: solved 2026-12-31 (play-tested by the user). Was: implemented 2026-12-31, waiting for the user's play-test. Was: draft 2026-12-29, size L, needs [sword-types](sword-types.feature.md) first.

## Idea

The user, 2026-12-29: a range of axes as the swords have (plan [sword-types](sword-types.feature.md)), from a crude, rusty axe used for
chopping wood upwards. Halberds and poleaxes, two-handed, are axes too. Names and looks: the agent's choice.

## Decided (the user)

* The first axe is a crude, rusty one for chopping wood.
* Halberds and poleaxes belong to the Axe skill and are two-handed.
* No relics among the basic weapons (the user, 2026-12-29); they are in [relic-weapons](../relic-weapons.feature.draft.opus.md).
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The axes

The agent's: names and looks (left to it by the user), and the steps (the swords'), dice, recovery, values and shops (open to change).

One-handed: damage 1d9, recovery 2 (today's axe), picture 2 x 3 cells.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `rusty_axe` | Rusty wood axe | a thick wedge brown with rust, a notched edge, a split haft bound with cord | 5 | start; treasure 0 |
| 2 | `carpenters_axe` | Carpenter's axe | a broad straight edge, a short curved haft, the iron worn bright at the edge | 30 | village smiths, level 1 |
| 4 | `axe` | Bearded axe | today's: a drawn-down beard, plain ash | 60 | village and town smiths, level 2 |
| 6 | `iron_axe` | War axe | narrow neck, wide crescent edge, langets down the haft | 180 | town smiths, level 4 |
| 8 | `steel_axe` | Steel axe | bright, slim, leather-bound grip | 320 | Kęstas, Kuzma (1), level 5 |
| 10 | `semigallian_axe` | Semigallian axe | a flared blade with a pierced cross, bronze rings on the haft | 550 | loot, level 5 |
| 12 | `riders_axe` | Rider's axe | small blade, a hammer behind it, an all-steel haft | 850 | Kuzma (1), level 6 |
| 14 | `boyars_axe` | Boyar's axe | blade and socket chased with silver beasts, dark red haft | 1400 | loot, level 6 |
| 16 | `voivodes_axe` | Voivode's axe | a long slim beard, gilded, garnets on the socket, a haft banded with silver | 2400 | loot, level 6 |

Two-handed: `two_handed` yes, damage 2d10, recovery 2.4, 2 cells wide, 6 to 9 high (the grid's height).

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `felling_axe` | Felling axe | a woodcutter's long axe, heavy wedge, dull | 15 | village smiths; treasure 0 |
| 3 | `long_axe` | Long axe | a broad thin crescent on a man-high haft | 75 | village and town smiths, level 3 |
| 6 | `bardiche` | Bardiche | a tall curved blade fixed to the shaft at two points | 200 | Kuzma, level 4 |
| 9 | `halberd` | Halberd | axe blade, back hook and top spike, plain iron | 430 | Kęstas (1), level 5 |
| 12 | `poleaxe` | Poleaxe | small blade, toothed hammer, spike, steel langets | 780 | Kuzma (1), level 6 |
| 15 | `order_halberd` | Order's halberd | a black cross cut through a bright blade, white and black shaft | 1250 | loot, level 6 |
| 18 | `princes_poleaxe` | Prince's poleaxe | gilded head, engraved, velvet-wrapped shaft with a tassel | 1900 | loot, level 6 |
| 21 | `oak_feller` | Oak-feller | a huge double blade, a haft of bog oak bound in iron | 3300 | loot, level 6 |

## Plan

Can be done in two steps, one-handed first; both belong to this plan.

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The id `axe` stays (old saves, shops, scenarios): it
  becomes "Bearded axe", attack 4. An axe in an old save gains +4: fine.
* **No new skill**: all use Axe, its ranks and its teachers. Nothing in the ranks tells one hand from two.
* **Start**: `skills.tsv` `start_item` of axe becomes `rusty_axe`, with the numbers of today's start axe (+0, 1d9).
* **Models**: 17 `build_*` in `tools/blender/models/items.py`: today's axe has no game model (it is built in `paper_doll.py`,
  `built_weapon`), so it gets one too and that branch goes. Share a helper (haft, socket, blade outline, spike, hammer); the
  outlines of the blades must differ, not only the colours.
* **Pictures**: `tools/weapon_render.py --skill axe` (its help says what a new weapon needs first). Look at its sheet, and at each on the
  doll: a long one's grip height in `WEAPONS`, its head clear of the face, its top inside the picture.
* **Shops** (`shops.tsv`): Tautvydas and Gailius the first three and the felling axe; Kęstas and Kuzma as in the tables. The
  loot-only ones are never sold. Check that each shelf still fits (16 x 9 cells): these are 2 cells wide.
* **Loot**: values set the treasure level. Together with the swords this evens out the melee finds at level 4 and up; how the best ones are
  weighed down is decided in sword-types, use the same.
* **Balance**: an average blow, dice and bonus: rusty 5, voivode's axe 21, felling axe 11, oak-feller 32; a little under the swords, for an axe
  master adds damage + L and a grandmaster pierces armour. Run `tools/fight_sim.py` with the lowest, a middle and the highest.
* **Tests**: the two ladders (0 to 16 by 2, 0 to 21 by 3, value rising with attack, every two-handed one covering the off hand); the start
  item; an old save's `axe` loads. Tests that count on today's axe change with it (`loot_test`, `weapon_ranks_test`).
* **Docs**: design/items.md (the ranges), glossary (halberd, poleaxe, bardiche).

## Implemented (the agent's choices)

* **Rows** as in the tables, each with its own description; the dice, recovery and values as planned. The id `axe` stays, now
  the bearded axe at +4.
* **Shops**: Tautvydas the carpenter's, bearded and felling axes; Gailius those and the long axe; Kęstas bearded, war (2), steel (2),
  long axe and halberd; Kuzma bearded, war, steel, rider's, long axe, bardiche and poleaxe. The rusty wood axe is not sold (as the
  wooden sword and the kitchen knife). Tautvydas has no long axe and the fort's smith stays at the bearded axe: with one more their
  shelf would spill onto a second page (axe_types_test checks the pages; Kęstas and Kuzma had two already).
* **Models**: `tools/blender/models/axes.py` (seventeen builders, taken in by items.py); the axe's old branch in `paper_doll.py`'s
  `built_weapon` is gone. A bit is a new blade section of `weapon_parts.py`, `wedge` (sharp at the edge, thick at the haft), from
  rows (z, edge's x, back's x, thickness); `crescent` makes a crescent or a fan. A bit is a broad flat face square to the doll's
  key light: as a plain colour or a light metal it mirrors it white, so the bits are full metals in darker colours than a
  sword's blade.
* **Pictures**: the narrow one-handed ones (rusty, steel, rider's, voivode's) are 1 x 3, the others 2 x 3; the two-handed 2 x 6
  (felling axe), 2 x 7 (oak-feller) and 2 x 9.
* **Balance** left as planned (`tools/weapon_range.py axe`): a blow rusty 5, voivode's 21, felling 11, oak-feller 32.
  `tools/fight_sim.py bandit-lair`, the level 9 party of the old bandit-lair play script with Darius on Axe expert 6, 24 tries:
  rusty axe and shield 20 won (the captain's fight 11 s), bearded axe, voivode's axe, halberd and oak-feller 24, felling axe 23;
  the captain's fight 4 to 9 s.
* **Tests**: `tests/unit/axe_types_test.cpp` (the two ladders, the start item, the old id, a two-handed one over axe and shield,
  the shelves, finds and sales); scenario `axe-types` (deleted once solved: its rules are in axe_types_test.cpp): the packs, a one-handed axe with the shield, the oak-feller and a halberd
  on the doll.

## Play-test

* `bin/game --play tests/play/axe-types.txt`: Darius, a master of Axe with the bearded axe and a shield; the other one-handed axes
  in his pack, the two-handed ones in Rūta's and Bruno's. Each picture in the grid, on the doll and in its info box; a halberd
  onto Darius's doll takes off the axe and the shield.
* A new game with a fighter who picks Axe: a rusty wood axe in the pack.
* The smiths' shelves at Laumkiemis (Tautvydas, before Darius: Space), Kernavė (Kęstas) and Belozersk (Kuzma).

## Play-test feedback

### Round 1 (2026-12-31)

- [x] Axe position on paper doll seems shifted by one cell to the right, and it's floating. This seems true for all axes
  Fixed: `paper_doll.py`'s `weapon_objects` centred a model on its bounding box, so a head reaching out to one side (an axe's
  bit) pushed the haft out of the fist. It now keeps the model's own x, the haft's axis. The pictures of the axes, and of the
  spear (its pennant), the rusty sword, the war hammer and the flail, which had the same fault in smaller measure, rendered again.
