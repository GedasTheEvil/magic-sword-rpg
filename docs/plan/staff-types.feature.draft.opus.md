# Staff types: six staves, from the hazel branch to the amber staff

Status: draft 2026-12-29, size M, needs [sword-types](sword-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: a range of staves as the swords have (plan [sword-types](sword-types.feature.draft.opus.md)), from +0 to +13.

## Decided (the user)

* +0 is a branch of a hazelnut tree; the best has +13.
* No relics among the basic weapons; they are in [relic-weapons](relic-weapons.feature.draft.opus.md).
* As for every weapon: the attack bonus adds to the damage too, and each is modelled in Blender with a picture of its own.

## The staves

The agent's, open to change: the names above +0, the steps (3 and 2 by turns, to end on 13), looks, dice, recovery, values, shops. All two-handed, damage
2d4, recovery 2 (today's staff), picture 1 x 8 cells, the krivūlė 2 wide.

| Attack | id | Name | Look | Value | Found |
|---|---|---|---|---|---|
| 0 | `hazel_branch` | Hazel branch | a crooked branch, bark on, a few twigs and two leaves left | 2 | start; treasure 0 |
| 3 | `staff` | Staff | today's: seasoned hazel, shod with iron | 25 | today's shops, level 1 |
| 5 | `pilgrims_staff` | Pilgrim's staff | a turned knob, a leather loop, a small tin badge | 90 | Wendel, Kęstas, level 3 |
| 8 | `ironbound_staff` | Iron-bound staff | dark ash, iron bands and studs at both ends | 270 | Kęstas (1), Gailius (1), level 4 |
| 10 | `krivule` | Krivūlė | the krivis' sign: a stave grown bent at the top, carved with signs, linen ribbons | 600 | Gailius (1), level 5 |
| 13 | `amber_staff` | Amber staff | black bog oak, a lump of clear amber held by silver roots | 1300 | loot, level 6 |

## Plan

* **Damage**: the attack bonus on the damage comes with [sword-types](sword-types.feature.draft.opus.md)
  (`Attack::damageBonus()`), so that plan goes first.
* **Rows** in `items/melee.tsv`, each with a description in our own voice. The id `staff` stays (old saves, shops, scenarios) and goes
  from +0 to +3.
* **Start**: `skills.tsv` `start_item` of staff becomes `hazel_branch`, with the numbers of today's start staff (+0, 2d4, 2).
* **Models**: six `build_*` in `tools/blender/models/items.py`: five new ones and today's staff, which has no game model (it is built in
  `paper_doll.py`, `built_weapon`; that branch goes). The heads must differ in outline, for the shafts look alike.
* **Pictures**: `tools/weapon_render.py --skill staff` (its help says what a new weapon needs first). Look at its sheet, and at each on the
  doll: the krivūlė's bend and the branch's twigs clear of the face.
* **The krivūlė** is the crooked staff a krivis sent round to call people together: say so in its description, and add it to the glossary.
  The krivis in Medvėgalis may have one in the hand later, not in this plan.
* **No magic of their own**: a staff gives no spell points nor power by its row; the enchantments (of the Well, of Wit) do that.
* **Shops** (`shops.tsv`): as in the table; the amber one is never sold. Check that each shelf still fits (16 x 9 cells): 8 high each.
* **Loot**: values set the treasure level; how the best ones are weighed down is decided in sword-types, use the same.
* **Balance**: an average blow, dice and bonus, and a second of recovery: branch 5, 2.5; staff 8, 4; amber staff 18, 9. Under the
  other two-handed weapons (32 to 33 a blow), as its +13 means; its ranks add armour class, damage and a stun. Run `tools/fight_sim.py`
  with the first and the last.
* **Tests**: the ladder (0, 3, 5, 8, 10, 13, value rising with attack, all two-handed); the start item; an old save's `staff` loads. Tests that
  count on today's numbers change with them.
* **Docs**: design/items.md (the range), glossary (krivūlė).

## Play-test

* `tests/play/staff-types.txt`: a master of Staff with a chest of all six. Each picture in the grid, on the doll and in its info box; each
  takes off the shield.
* A new game with a character who picks Staff: a hazel branch in the pack.
* The shelves of Tautvydas, Kęstas and Gailius.
