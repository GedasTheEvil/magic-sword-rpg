# Spear types: eleven spears, pitchforks and tridents among them

Status: draft 2026-12-29, size L, needs [sword-types](sword-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: a range of spears as the swords have (plan [sword-types](sword-types.feature.draft.opus.md)), from a crude one, a sharp rock (or
obsidian) on a stick, upwards. Tridents and pitchforks are spears too. Names and looks: the agent's choice.

## Decided (the user)

* The first spear is a sharp stone on a stick.
* Tridents and pitchforks belong to the Spear skill.
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The spears

The agent's: names and looks (left to it by the user), and the steps, dice, recovery, values and shops (open to change). The stone is flint: obsidian
does not occur in these lands, flint does. One range, for all are two-handed until the master rank
holds them in one hand; +0 to +20 by 2, so that the forks have rungs of their own.

Damage 1d10 (the last two 2d10), recovery 2 (Leitis spear 1.9, as today), `two_handed` yes, picture 1 x 9 cells, the forks and tridents 2 wide.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `flint_spear` | Flint spear | a chipped grey flint tied with sinew into a split, crooked stick | 3 | start; treasure 0 |
| 2 | `pitchfork` | Pitchfork | two iron tines, one bent, a shaft polished by hands | 10 | village smiths, level 1 |
| 4 | `spear` | Spear | the current model | 30 | village and town smiths, level 1 |
| 6 | `boar_spear` | Boar spear | a broad leaf with a crossbar under it, bark left on the shaft | 90 | Gailius, Kuzma, level 3 |
| 8 | `fishing_trident` | Fishing trident | three barbed tines, tarred cord, a net float on the shaft | 170 | Tautvydas (1), Kuzma, level 4 |
| 10 | `steel_spear` | Steel spear | a long bright head with a midrib, steel langets | 320 | Kęstas (1), level 5 |
| 12 | `knights_lance` | Knight's lance | a slim point, a hand guard, painted white and black | 550 | Wendel (1), level 5 |
| 14 | `war_fork` | War fork | two long straight steel tines, a side hook | 850 | Kuzma (1), level 6 |
| 16 | `winged_spear` | Winged spear | wings under a pattern-welded head, silver on the socket | 1400 | loot, level 6 |
| 18 | `leitis_spear` | Leitis spear | the current model | 2000 | never; treasure 0, rank master |
| 20 | `sea_trident` | Trident of the waves | Bangpūtys' sign: green bronze, three tines like breaking waves, amber in the socket | 3000 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.draft.opus.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The ids `spear` and `leitis_spear` stay (old saves, shops,
  scenarios) with the numbers above; both gain in an old save: fine.
* **The Leitis spear** is "the best of its kind short of relics" (design/items.md, Leitis gear), and `leitis_gear_test.cpp` checks that no other
  spear matches it. So it moves from +4 to +18, its dice 2d10 without today's +3 (the bonus is damage now). The trident of the waves
  above it is the relic: the test leaves that one out by name.
* **No new skill**: all use Spear, its ranks and its teachers. A master holds each of them in one hand, the forks too (`takesSlot`
  asks the skill only).
* **Start**: `skills.tsv` `start_item` of spear becomes `flint_spear`, with the numbers of today's start spear (+0, 1d10).
* **Models**: nine new `build_*` in `tools/blender/models/items.py`. A shared helper for shaft, socket and lashing; the heads must
  differ in outline, for the shafts look alike.
* **Pictures**: `tools/weapon_render.py --skill spear` (its help says what a new weapon needs first). A spear fills the grid's 9 rows; a fork 2 cells wide
  must not cover the face on the doll. Look at the sheet and at each on the doll.
* **Shops** (`shops.tsv`): as in the table. The loot-only ones are never sold. Check that each shelf still fits (16 x 9 cells): a spear takes a
  whole column, so show few of each.
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average blow, dice and bonus: flint 5.5, spear 9.5, winged spear 21.5, Leitis spear 29, trident of the waves 31, and an expert adds
  damage + L. A master carries a shield beside it, so it should stay under the best two-handed sword (33). Run `tools/fight_sim.py`
  with the lowest, a middle and the highest.
* **Tests**: the ladder (0 to 20 by 2, value rising with attack, all two-handed); the start item; a master with a trident and a shield; an old
  save's `spear` and `leitis_spear` load. Tests that count on today's spears change with them.
* **Docs**: design/items.md (the range, the Leitis gear), glossary (flint spear, war fork, trident).

## Play-test

* `tests/play/spear-types.txt`: a master of Spear with a shield and a chest of all eleven. Each picture in the grid, on the doll and in
  its info box; the shield stays on beside a trident.
* A new game with a fighter who picks Spear: a flint spear in the pack.
* The smiths' shelves at Laumkiemis, Medvėgalis and Belozersk.
