# Spear types: ten spears, pitchforks and tridents among them

Status: solved 2026-12-31 (play-tested by the user). Was: implemented 2026-12-31, waiting for the user's play-test. Was: draft 2026-12-29, size L, needs [sword-types](sword-types.feature.md) first.

## Idea

The user, 2026-12-29: a range of spears as the swords have (plan [sword-types](sword-types.feature.md)), from a crude one, a sharp rock (or
obsidian) on a stick, upwards. Tridents and pitchforks are spears too. Names and looks: the agent's choice.

## Decided (the user)

* The first spear is a sharp stone on a stick.
* Tridents and pitchforks belong to the Spear skill.
* No relics among the basic weapons (the user, 2026-12-29); they are in [relic-weapons](../relic-weapons.feature.draft.opus.md).
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The spears

The agent's: names and looks (left to it by the user), and the steps, dice, recovery, values and shops (open to change). The stone is flint: obsidian
does not occur in these lands, flint does. One range, for all are two-handed until the master rank
holds them in one hand; +0 to +18 by 2, so that the forks have rungs of their own.

Damage 1d10 (the last one 2d10), recovery 2 (Leitis spear 1.9, as today), `two_handed` yes, picture 1 x 9 cells, the forks and tridents 2 wide.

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

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The ids `spear` and `leitis_spear` stay (old saves, shops,
  scenarios) with the numbers above; both gain in an old save: fine.
* **The Leitis spear** is "the best of its kind short of relics" (design/items.md, Leitis gear), and `leitis_gear_test.cpp` checks that no other
  spear matches it. So it moves from +4 to +18, its dice 2d10 without today's +3 (the bonus is damage now), and stays
  the top of the range.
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
* **Balance**: an average blow, dice and bonus: flint 5.5, spear 9.5, winged spear 21.5, Leitis spear 29, and an expert adds
  damage + L. A master carries a shield beside it, so it should stay under the best two-handed sword (33). Run `tools/fight_sim.py`
  with the lowest, a middle and the highest.
* **Tests**: the ladder (0 to 18 by 2, value rising with attack, all two-handed); the start item; a master with a trident and a shield; an old
  save's `spear` and `leitis_spear` load. Tests that count on today's spears change with them.
* **Docs**: design/items.md (the range, the Leitis gear), glossary (flint spear, war fork, trident).

## Implemented (the agent's choices)

* **Rows** as in the table, each with its own description; 1d10, recovery 2, all two-handed. The ids stay: `spear` now +4 (was
  +0) and `leitis_spear` +18 at 2000 gold (was +4, 700), 2d10, 1.9, master's rank, `two_handed` yes like the rest (a master holds
  any spear in one hand).
* **Shops**: Tautvydas the pitchfork, the smiths the spear, Gailius and Kuzma the boar spear (2), Kuzma the fishing trident and
  the war fork (1 each), Kęstas the steel spear (1), Wendel the knight's lance (1). Tautvydas does not sell the trident: with it
  his shelf spills onto a second page. The village smiths' and Kuzma's shelves hold their long wares first (tallest first) so they
  fit their pages (spear_types_test checks them).
* **Models**: `tools/blender/models/spears.py` (eight builders, taken in by items.py; shaft, socket, butt, langets, tines, barbs
  shared there). Heads: a chipped flint lashed with sinew into a crooked stick, two tines (one bent), a broad leaf over a
  crossbar, three barbed tines with tarred cord and a float, a long head on langets, a slim point over a vamplate on a
  white-and-black shaft, two long tines with a side hook, a pattern-welded head with wings over silver bands.
* **Pictures**: 1 x 9, the pitchfork, the trident and the war fork 2 x 9.
* **Balance** left as planned (`tools/weapon_range.py spear`): a blow flint 5.5, spear 9.5, winged 21.5, Leitis 29.
  `tools/fight_sim.py bandit-lair`, the level 9 party of the old bandit-lair play script with Darius on Spear expert 6 and no
  shield, 24 tries: flint spear 23 won (the captain's fight 7 s), steel spear and winged spear 24 (5 s).
* **Tests**: `tests/unit/spear_types_test.cpp` (the ladder, the start item, the old ids, an expert's spear over a shield, a
  master's beside it, the shelves, finds and sales); scenario `spear-types` (deleted once solved: its rules are in spear_types_test.cpp): the packs, a master's trident with a shield and an
  expert's war fork on the doll.

## Play-test

* `bin/game --play tests/play/spear-types.txt`: Darius, a master of Spear with the steel spear and a shield; the other nine in his
  pack and Rūta's, Bruno an expert with the war fork. Each picture in the grid, on the doll and in
  its info box; the shield stays on beside a trident.
* A new game with a fighter who picks Spear: a flint spear in the pack.
* The smiths' shelves at Laumkiemis, Medvėgalis and Belozersk.
