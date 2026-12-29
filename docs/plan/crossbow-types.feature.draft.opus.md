# Crossbow types: eight crossbows, from the practice crossbow to the grand arbalest

Status: draft 2026-12-29, size M, needs [sword-types](sword-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: a range of crossbows as the swords have (plan [sword-types](sword-types.feature.draft.opus.md)), from +0 to +14.

## Decided (the user)

* +0 is the practice crossbow, +14 the grand arbalest.
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The crossbows

The agent's, open to change: the names between the two ends, looks, steps of 2 (the swords'), dice, recovery, values, shops. Picture 3 x 4 cells as
today, the last two up to 4 x 5.

| Attack | id | Name | Damage | Recovery | Look | Value | Found |
|---|---|---|---|---|---|---|---|
| 0 | `practice_crossbow` | Practice crossbow | 2d6 | 3.4 | a plain plank stock, a thin ash bow, cord lashing, target paint worn off | 15 | start; treasure 0 |
| 2 | `hunting_crossbow` | Hunting crossbow | 2d6 | 3.4 | short and light, a carved hare on the stock, no stirrup | 60 | Reinhold, level 2 |
| 4 | `crossbow` | Crossbow | 2d6 | 3.4 | the current model | 120 | Reinhold, level 3 |
| 6 | `horn_crossbow` | Horn crossbow | 2d6 | 3.4 | a thick bow of glued horn and sinew under birch bark | 220 | Reinhold, level 4 |
| 8 | `steel_crossbow` | Steel crossbow | 3d6 | 3.2 | the current model | 350 | Reinhold, level 5 |
| 10 | `windlass_crossbow` | Windlass crossbow | 3d6 | 3.2 | a heavy steel bow, crank and pulleys at the butt | 650 | Reinhold (1), level 5 |
| 12 | `order_arbalest` | Order's arbalest | 3d6 | 3.2 | white stock with a black cross, a broad blued bow | 1100 | Reinhold (1), level 6 |
| 14 | `grand_arbalest` | Grand arbalest | 3d6 | 3.2 | the widest bow, a dark stock inlaid all over with bone and brass, a toothed rack | 2200 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.draft.opus.md)
  (`Attack::damageBonus()`, shots included), so that plan goes first.
* **Rows** in `items/ranged.tsv`, each with a description in our own voice. The ids `crossbow` and `steel_crossbow` stay (old saves, shops,
  scenarios) with the numbers above; both gain in an old save (+4, +6): fine.
* **Start**: `skills.tsv` `start_item` of crossbow becomes `practice_crossbow`, with the numbers of today's start crossbow (+0, 2d6, 3.4).
* **Models**: six new ones in `tools/blender/models/items.py`. `build_crossbow` takes `steel` only: give it parameters (stock, the bow's width,
  thickness and material, stirrup, winding gear, inlay). The outlines must differ, not only the colours.
* **Pictures**: `tools/weapon_render.py --skill crossbow` (its help says what a new weapon needs first: here `RANGED`). Look at its
  sheet, and at each on the doll: it hangs on the back, so its bow must show beside the shoulders.
* **Shop**: Reinhold only. Crossbows are sold in the Order's town alone (design/skills.md; `order_shops_test`, `crossbow_skill_test` and
  `slavic_shops_test` check it, let them check every crossbow). Six kinds of 3 x 4 cells beside his plate do not fit in today's
  numbers: one or two of each, and check that the shelf (16 x 9 cells) holds them all.
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average shot, dice and bonus, and a second of recovery: practice 7, 2.1; crossbow 11, 3.2; steel 18.5, 5.8; grand arbalest 24.5, 7.7.
  Per shot that is about the best one-handed sword (22), per second less (12.2), for it strikes from 30 m.
* **Tests**: the ladder (0 to 14 by 2, value rising with attack); the start item; an old save's `crossbow` and `steel_crossbow` load.
  `crossbow_skill_test` compares the crossbow with the bow (harder, slower): keep that true.
* **Docs**: design/skills.md (its line with both crossbows' numbers), design/items.md (the range), glossary (arbalest).

## Play-test

* `tests/play/crossbow-types.txt`: a master of Crossbow with a chest of all eight and a target in range. Each picture in the grid, on the
  doll and in its info box; a shot with the first and the last.
* A new game with a fighter who picks Crossbow: a practice crossbow in the pack.
* Reinhold's shelf in Ritterburg.
