# Bow types: six bows, from the practice bow to the Foreign longbow

Status: draft 2026-12-29, size M, needs [sword-types](sword-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: a range of bows as the swords have (plan [sword-types](sword-types.feature.draft.opus.md)), from +0 to +10.

## Decided (the user)

* +0 is the practice bow, +10 the "Foreign longbow".
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The bows

The agent's, open to change: the names between the two ends, looks, steps of 2 (the swords'), dice, recovery, values, shops. Picture 1 x 5 cells as
today, the longbow 1 x 7.

| Attack | id | Name | Damage | Recovery | Look | Value | Found |
|---|---|---|---|---|---|---|---|
| 0 | `practice_bow` | Practice bow | 1d6 | 2 | a bent hazel stick, bark left on, a knotted string | 8 | start; treasure 0 |
| 2 | `hunting_bow` | Hunting bow | 1d6 | 2 | short, smooth ash, a fur-wrapped grip | 25 | Tautvydas, Radko, Gailius, level 1 |
| 4 | `bow` | Bow | 1d6 | 2 | the current model | 50 | today's five shops, level 2 |
| 6 | `composite_bow` | Composite bow | 2d4 | 1.8 | the current model | 150 | Kęstas, Kuzma, level 4 |
| 8 | `steppe_bow` | Steppe bow | 2d4 | 1.8 | a rider's: small, strongly recurved, black horn and red lacquer, bone ears | 400 | Kuzma (1), level 5 |
| 10 | `foreign_longbow` | Foreign longbow | 2d4 | 2 | man-high, one slim stave of two colours, pale outside and dark within, horn nocks, a waxed grip | 1200 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.draft.opus.md)
  (`Attack::damageBonus()`, shots included), so that plan goes first.
* **Rows** in `items/ranged.tsv`, each with a description in our own voice. The ids `bow` and `composite_bow` stay (old saves, shops, scenarios)
  with the numbers above; both gain +4 in an old save: fine.
* **"Foreign"**: in this world the word also stands for the unnamed strangers (the Foreign buckle, scroll, cloth and coins, clues to the devil
  worshippers, game-lore.md). See the open question; until it is answered the description says only that it came from far away and that no
  tree here gives such a stave, with none of the strangers' signs on it.
* **Start**: `skills.tsv` `start_item` of bow becomes `practice_bow`, with the numbers of today's start bow (+0, 1d6, 2).
* **Models**: four new ones in `tools/blender/models/items.py`, each with its draw (`FRAMED`, as both bows have now). `bow_point` and `build_bow` take
  `composite` only: give them a shape (height, belly, recurve, grip) and materials.
* **Pictures**: `tools/weapon_render.py --skill bow` (its help says what a new weapon needs first: here `RANGED`). Look at its sheet, and at
  each on the doll; and at a drawn one in the first-person view, if the party's bow is shown there.
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average shot, dice and bonus, and a second of recovery: practice 3.5, 1.8; bow 7.5, 3.8; composite 11, 6.1; steppe 13, 7.2;
  longbow 15, 7.5 (the grand arbalest of [crossbow-types](crossbow-types.feature.draft.opus.md) 24.5, 7.7). A bow master shoots two arrows, and
  each has the whole bonus: 15 a second with the longbow, from 30 m, above the best one-handed sword (12.2). Check it with
  `tools/fight_sim.py`; if it is too much, the second arrow gets the dice without the bonus.
* **Tests**: the ladder (0 to 10 by 2, value rising with attack); the start item; both arrows of a master with the bonus; an old save's `bow` and
  `composite_bow` load. Tests that count on today's numbers change with them (combat, stats, the info box's "Attack: +2").
* **Docs**: design/skills.md (its line with both bows' numbers), design/items.md (the range).

## Open questions

* Is the Foreign longbow made by the strangers (the devil worshippers' people), as a clue like their buckle and cloth, or just
  a fine bow from a far land? As drafted: just a far land.

## Play-test

* `tests/play/bow-types.txt`: a master of Bow with a chest of all six and a target in range. Each picture in the grid, on the doll and in
  its info box; a shot with the first and the last.
* A new game with a hunter: a practice bow in the pack.
* The shelves of Tautvydas, Radko and Kuzma.
