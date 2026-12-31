# Shield types: eleven shields, from the practice shield to the Leitis pavise

Status: draft 2026-12-31, size M, needs nothing first.

## Idea

The user, 2026-12-31: a range of shields, as the weapons have (plan [sword-types](solved/sword-types.feature.md)), with rendered looks as the
spell books and rune stones have (plans [spell-book-looks](solved/spell-book-looks.feature.md),
[rune-stone-looks](solved/rune-stone-looks.feature.md)). Today there are two: the round shield (+4, 3 x 3 cells) and the Leitis shield (+9, 2 x 4).

## Decided (the user)

* Sizes from 2 x 2 cells (small) to 3 x 7 (large).
* Armour class from +2 (a small wooden practice shield) to +22 (the best large one).
* Prices from 40 gold (the practice shield) to about 3300 (the Leitis shield); those between shifted up to fit (the agent's).
* The Leitis shield is the +22 one, rank master, not to be had yet; +22 stays (the user, 2026-12-31, on the whole table: "looks fine").
* No big paper-doll calculations: see Pictures.

## The shields

The agent's, seen and accepted by the user: names between the ends, looks, steps (2, as the one-handed weapons), sizes between, values, shops. The size never
shrinks as the armour class rises.

| Armour | id | Name | Look | Cells | Value | Found |
|---|---|---|---|---|---|---|
| 2 | `practice_shield` | Practice shield | round, three raw planks and a cross batten, sword nicks, no metal | 2 x 2 | 40 | start; treasure 0 |
| 4 | `round_shield` | Round shield | today's: blue with ochre rays, iron boss, now small | 2 x 2 | 80 | today's shops, level 3 |
| 6 | `banded_shield` | Banded shield | a bigger round one, red and black quarters, iron rim and bands | 3 x 3 | 150 | village and town smiths, level 4 |
| 8 | `riders_shield` | Rider's shield | a small Baltic pavise: near square, a ridge down its middle, ochre hide | 3 x 4 | 250 | Kęstas, Kuzma, level 4 |
| 10 | `heater_shield` | Heater shield | flat top, pointed foot, two plain fields of white and black | 3 x 4 | 390 | Wendel, Reinhold, level 5 |
| 12 | `almond_shield` | Almond shield | round top, long point, red with a pale sun | 3 x 5 | 590 | Kuzma (1), level 5 |
| 14 | `steel_shield` | Steel shield | a heater all of bright steel, fluted, brass rivets | 3 x 5 | 880 | Reinhold (1), level 6 |
| 16 | `order_shield` | Order's shield | tall, white, the Order's dark mark, a black iron rim | 3 x 6 | 1250 | loot, level 6 |
| 18 | `boyars_shield` | Boyar's shield | a long almond, dark red leather, silver beasts, a gilt boss | 3 x 6 | 1800 | loot, level 6 |
| 20 | `oak_pavise` | Bog-oak pavise | near black oak, a broad ridge, iron straps, amber studs | 3 x 7 | 2500 | loot, level 6 |
| 22 | `leitis_shield` | Leitis shield | today's design, taller: brown leather, red lozenge with the duke's sign | 3 x 7 | 3300 | never; treasure 0, rank master |

## Plan

* **Rows** in `items/armour.tsv` (`off_hand`, `shield`), each with a description in our own voice. The ids `round_shield` and `leitis_shield` stay
  (old saves, shops, scenarios). No rank needed but for the Leitis shield, as the weapon ranges.
* **The Leitis shield** is the best of its kind short of relics (design/items.md, Leitis gear; `leitis_gear_test.cpp` checks it), so it goes from
  +9 to +22 and tops the range, as the Leitis spear does in [spear-types](spear-types.feature.draft.opus.md).
* **Start**: `skills.tsv` `start_item` of shield becomes `practice_shield`: +2 against today's +4.
* **Script**: `tools/blender/models/shields.py` (the looks) and `tools/shields.py [--sheet] [NAME...]`, built as `spell_books.py` of both folders:
  the stage of `item_stage.py`, one Blender run for the batch, `fit` of `ui_icons.py` into the row's cells. One helper for a board from
  an outline (half width by height), a bend, a rim and a painted face; the outlines must differ, not only the paint. Reuse the
  outlines and signs of `leitis_shield`, `order_shield`, `druzhina_shield` and `shield` in `paper_doll.py`.
* **Pictures**: `media/textures/inventory/armour/<id>.png`, 64 pixels a cell. Every shield has the same pose: seen from its front, turned a little
  as the doll's left arm is (`YAW` there), light from the top left. No body, no fist, no posing on the doll: the one picture serves the
  grid and the doll.
* **Place on the doll**: the tool writes `doll_offset` by one rule: centred on the left fist (339 285, `ANCHORS` in character_screen.cpp), but
  its top never above y 150, so a tall one hangs lower and leaves the face free: `x = 339 - w / 2`, `y = max(150, 285 - h / 2)`. A
  3 x 7 one then ends at y 598, at the ankles.
* **Remove** `round_shield` and `leitis_shield` from `ITEM_LAYERS` in `paper_doll.py`, so that `tools/paper_doll.py` cannot paint over the renders
  (its `FULL_SET` sheet needs the ready picture then; `duke_sign.py`'s help names the old command). Keep the builders
  `leitis_shield`, `order_shield` and `druzhina_shield`: the guards' models carry them (`villager.py`).
* **No model** in the world: armour has none.
* **Old saves**: the Leitis shield grows from 2 x 4 to 3 x 7. A load moves a grown item to the first free place, else drops it
  (save_game.cpp); it is neither sold nor found yet, so nothing more is needed. The round shield shrinks: fine.
* **Shops** (`shops.tsv`): as in the table; the loot-only ones are never sold. Few of each: the big ones fill a shelf page (16 x 9 cells).
* **Loot**: values set the treasure level; the dearest are rarer by the rule the weapons use (`pickFind`). Armour has few rows, so ten more
  make shields a big part of the armour found: count it before and after, and report it.
* **Sound**: `wornAsMetal` calls every shield metal; the practice shield is bare wood. Leave it, or go by the row: the implementer's choice.
* **Balance**: +22 is nearly a second knight's plate (+24), on top of the Shield skill's own bonus. Hit chance is
  `(5 + 2 attack) / (5 + 2 attack + armour class)`: a bandit captain (attack 17) hits armour class 40 at 49 %, 60 at 39 %. Run
  `tools/fight_sim.py` with the practice, the almond and the bog-oak shield. The numbers are the user's: report, do not change them.
* **Tests** (`shield_types_test.cpp`): the ladder (2 to 22 by 2, value rising, cells never shrinking, from 2 x 2 to 3 x 7); the start item; a
  two-handed weapon takes the largest off; shops and finds; an old save's two ids load. Tests that count on today's change with it.
* **Docs**: design/items.md (the range, beside Weapon ranges; the Leitis gear), modeling.md, development.md, where-is-x, glossary (heater, pavise).

## Play-test

* `tests/play/shield-types.txt`: a master of Shield with a chest of all eleven. Each in the grid, on the doll (over a shirt and over plate)
  and in its info box: eleven different shields, the face free behind the tallest.
* The armour class on the Stats page rises by 2 from one to the next.
* A new game with a fighter who picks Shield: a practice shield in the pack.
* The shelves of Kęstas, Kuzma, Wendel and Reinhold.
* `tests/out/shields.png`, the sheet: side by side, the best ones the richest.
