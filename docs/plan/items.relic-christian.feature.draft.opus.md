# Christian relics: a saint's mace, a crossbow, a heavy armour

Status: draft 2026-12-29, size L, needs [relic-weapons](items.relic-weapons.feature.draft.opus.md), [crossbow-types](items.crossbow-types.feature.draft.opus.md) first.

## Idea

The four relics of plan [relic-weapons](items.relic-weapons.feature.draft.opus.md) all belong to the old gods. The user, 2026-12-29: add Christian ones later, for
example a saint's mace, a crossbow, a heavy armour.

## Decided (the user)

* Later than the first four, as a plan of its own.
* The kinds: a saint's mace, a crossbow, a heavy armour.
* The rules of relic-weapons hold: found by chance, several enchantments baked in, 30,000 to 50,000 gold, weapons +20 to +30, elemental
  damage from 15 a hit, the drawbacks (opposing element -20; two or more schools of magic endurance -10).
* The plate gives armour 80 (the user, 2026-12-29). Armour is to be rebalanced and get type ranges in later drafts of its own.
* Relics are not tied to the path: either one can find and use all of them.

## The relics

The agent's within these rules, open to change: names, numbers, looks. No saint is named: "the saint" is a figure of our own.

| id | Name | Bonus | Dice | Enchantments | Drawback | Price | Look |
|---|---|---|---|---|---|---|---|
| `saints_mace` | Saint's mace | attack 22 | 1d6 | Spirit and Body Magic (each skill up by half, rounded down), spell points +30 | endurance -10 | 45,000 | a silver head shaped as a small shrine, a splinter of bone behind crystal, a white grip; one-handed |
| `martyrs_crossbow` | Martyr's crossbow | attack 26 | 3d6 | 16 fire a hit, accuracy +15, speed +10 | water resistance -20 | 40,000 | a pale stock scorched along one side, gilt flames on the bow, a cross as the sight |
| `archangels_plate` | Archangel's plate | armour 80 | | hit points +40, endurance +15, body resistance +20 | speed -10 | 50,000 | white enamelled plate edged with gold, wings chased on the breast |

## Plan

* **Rows** with the `relic` column that relic-weapons adds; it must work in `ranged.tsv` and `armour.tsv` too, not only in `melee.tsv`.
* **An armour as a relic** is new: relic-weapons' tests ask for an attack bonus and elemental damage; for armour it is the armour value instead, far above the Knight's
  plate's 24 of today. It does no elemental damage and raises no magic, so no drawback rule covers it: speed -10 is the agent's proposal.
* **The mace** suits the Missionary: it raises the self schools, as the Hearth staff raises the elements for the Sorcerer.
* **Finding**: they join the one pool of relics not given yet, so each relic gets rarer.
* **Models**: the mace and the crossbow in `tools/blender/models/items.py`, pictures by `tools/weapon_render.py`; the plate is fitted to the bodies by
  `tools/paper_doll.py`, as all armour.
* **Leitis gear**: `leitis_gear_test.cpp` leaves the relic armour out too.
* **Lore**: a line for each in game-lore.md, glossary rows, descriptions in our own voice.
* **Tests**: the rules above for each; the crossbow's fire on a shot, the plate's effects worn and off; never in the usual treasure or a shop; an old
  save has given none of them.

* **Balance**: 80 is set with the coming armour rebalance in mind. If this plan is done before it, check with `tools/fight_sim.py` how often the
  hardest monsters still hit the wearer.

## Open questions (to refine with the user)

* The plate's drawback: speed -10, or something else?

## Play-test

* `tests/play/relic-christian.txt`: a Missionary with Mace, a fighter with Crossbow and Heavy armour, a chest of the three, a monster to shoot.
  The mace raises Spirit and Body on the Skills page; a bolt names its fire damage; the plate shows on the doll. Each drawback stands in red.
