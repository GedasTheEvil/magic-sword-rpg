# Axe types: nine axes, eight two-handed axes, halberds and poleaxes among them

Status: draft 2026-12-29, size L, needs [sword-types](sword-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: a range of axes as the swords have (plan [sword-types](sword-types.feature.draft.opus.md)), from a crude, rusty axe used for
chopping wood upwards. Halberds and poleaxes, two-handed, are axes too. Names and looks: the agent's choice.

## Decided (the user)

* The first axe is a crude, rusty one for chopping wood.
* Halberds and poleaxes belong to the Axe skill and are two-handed.
* No relics among the basic weapons (the user, 2026-12-29); they are in [relic-weapons](relic-weapons.feature.draft.opus.md).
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

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.draft.opus.md)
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

## Play-test

* `tests/play/axe-types.txt`: a master of Axe with a chest of all seventeen. Each picture in the grid, on the doll and in its info box; a
  halberd takes off the shield.
* A new game with a fighter who picks Axe: a rusty wood axe in the pack.
* The smiths' shelves at Laumkiemis, Kernavė and Belozersk.
