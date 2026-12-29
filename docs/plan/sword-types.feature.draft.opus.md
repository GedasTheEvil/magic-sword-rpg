# Sword types: nine swords, eight two-handed swords

Status: draft 2026-12-29, size L, needs nothing first.

## Idea

The user, 2026-12-29: there is one sword model only (a nice bronze one). A whole range of swords is wanted; they differ mainly
in the attack bonus, and in the picture. One-handed: +0 to +16 in steps of 2. A new category, two-handed swords: +0 to +21
in steps of 3.

## Decided (the user)

* +0 wooden sword (the starting weapon), +2 rusty old sword, +4 bronze sword (the current model), +6 iron sword.
* The attack bonus is the main difference; every sword has its own picture.

## The swords

All but the four above are the agent's proposals: names, looks, values, shops. Values set the treasure level
(`TREASURE_VALUE`, loot.cpp).

One-handed: damage 3d3, recovery 1.8 (today's sword), picture 1 x 4 cells.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `wooden_sword` | Wooden sword | carved ash, cord grip, dents | 5 | start; treasure 0 |
| 2 | `rusty_sword` | Rusty old sword | pitted brown blade, a chipped edge, bare tang half wrapped | 40 | village smiths, level 2 |
| 4 | `sword` | Bronze sword | the current model | 100 | village and town smiths, level 3 |
| 6 | `iron_sword` | Iron sword | dark plain blade, short straight guard, leather grip | 200 | town smiths, level 4 |
| 8 | `steel_sword` | Steel sword | bright blade, one fuller, disc pommel | 350 | Wendel, Kęstas (1), level 5 |
| 10 | `curonian_sword` | Curonian sword | lobed pommel, hilt inlaid with silver | 600 | loot, level 5 |
| 12 | `knights_sword` | Knight's sword | long cross guard, wheel pommel, red grip | 900 | Wendel (1), level 6 |
| 14 | `damask_sword` | Damask sword | wavy pattern in the steel, brass hilt | 1500 | loot, level 6 |
| 16 | `dukes_sword` | Duke's sword | gilded hilt, amber in the pommel, engraved blade | 2500 | loot, level 6 |

Two-handed: `two_handed` yes, skill sword, damage 4d5, recovery 2.2, picture about 1 x 6 cells (2 wide where the guard needs it;
the grid is 9 high).

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `wooden_greatsword` | Wooden greatsword | a drill sword of oak, blunt | 15 | village smiths; treasure 0 |
| 3 | `rusty_greatsword` | Rusty greatsword | pitted, the point broken off | 80 | village smiths, level 3 |
| 6 | `iron_greatsword` | Iron greatsword | dark, broad, plain | 200 | town smiths, level 4 |
| 9 | `steel_greatsword` | Steel greatsword | bright, long leather grip, ring guard | 450 | Wendel, Kęstas (1), level 5 |
| 12 | `order_greatsword` | Order's greatsword | white grip, a black cross on the pommel | 800 | Wendel (1), level 6 |
| 15 | `flame_sword` | Flame-bladed sword | a waved blade, side lugs | 1300 | loot, level 6 |
| 18 | `headsman_sword` | Headsman's sword | broad, square tip, short guard | 2000 | loot, level 6 |
| 21 | `giants_sword` | Giant's sword | huge, old, runes along the fuller, fur-wrapped grip | 3500 | loot, level 6 |

## Plan

Can be done in two steps, one-handed first; both belong to this plan.

* **Rows** in `items/melee.tsv`, each with a description in our own voice. The id `sword` stays (old saves, shops, scenarios):
  it becomes "Bronze sword", attack 4, and its description says bronze. A sword in an old save thereby gains +4: fine.
* **No new skill**: two-handed swords use Sword, its ranks and its teachers. The code has what they need: `two_handed`
  covers the off hand, the info box says "two-handed", `offHandWeapon` already refuses them for a master's second sword.
* **Start**: `skills.tsv` `start_item` of sword becomes `wooden_sword`. It has the numbers of today's start sword (+0, 3d3), so
  the start's balance does not change.
* **Models**: a `build_*` for each new one in `tools/blender/models/items.py` (16 new), exported to
  `media/models/items/weapons/`. Share a helper for blade, guard, grip and pommel with parameters, but the silhouettes must differ
  (guard, pommel, blade width, tip), not only the colour: the picture is how the player tells them apart.
* **Pictures** with `tools/paper_doll.py` (an entry each in its item list and in `WEAPONS` of `models/paper_doll.py`), which
  also writes `doll_offset`. Look at each on the doll and in the grid, and at all of them side by side on one sheet.
* **Shops** (`shops.tsv`): Tautvydas and Gailius sell rusty and bronze and the wooden greatsword; Kęstas and Kuzma bronze and iron;
  Wendel steel, the knight's and the Order's. The loot-only ones are never sold. Check that each shelf still fits (16 x 9 cells).
* **Loot**: `rollTreasure` picks the kind, then any item of it with equal chance. No other melee weapon but the leitis spear
  (never found) is worth more than 60 today, so from level 4 up every melee find would be a sword, and at level 6 +12 is as likely as +21. Weigh the
  better ones down (a `treasure` override cannot: 6 is the top), or accept it and say so in the report.
* **Balance**: `attack` is only the chance to hit, no damage. At a total attack of 14 against armour class 18 a blow lands
  65 %, with +16 more 78 %; against 30, 52 % and 68 %. Run `tools/fight_sim.py` with the lowest and the highest sword.
* The magic sword (plan [magic-sword](magic-sword.feature.draft.opus.md)) must stay above all of these: more than +16 one-handed, or +21
  if it is two-handed. Its numbers are open there.
* **Tests**: the two ladders (attack 0 to 16 by 2, 0 to 21 by 3, value rising with attack, every two-handed one
  covering the off hand); the start item; a master's off hand refuses a two-handed one; an old save's `sword` loads. Existing tests and
  scenarios that count on `sword` with +0 or the name "Sword" change with it (combat, stats, shops, `fight_sim_test.py`).
* **Docs**: design/items.md (the ranges), trade.md's "the Sword costs 100", glossary (two-handed sword).

## Open questions

* Does the bonus also add to damage, as in MM6 to 8 (there +16 is +16 to hit and to damage)? As drafted: to hit only, like every
  weapon here. Then the high swords gain little against weak armour. Adding it would change all weapons and is a plan of its own.
* The proposed names and looks above +6, and all of the two-handed ones.

## Play-test

* `tests/play/sword-types.txt`: a master of Sword with a chest of all seventeen. Each picture in the grid, on the doll and in its info
  box; a two-handed one takes off the shield; a second one-handed sword goes to the off hand.
* A new game with a fighter: a wooden sword in the pack.
* The smiths' shelves at Laumkiemis, Kernavė and Ritterburg.
