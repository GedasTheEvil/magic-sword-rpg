# Relic weapons: the Sun hammer, the Thunder axe, the Trident of the waves

Status: draft 2026-12-29, size L, needs [sword-types](sword-types.feature.draft.opus.md), [axe-types](axe-types.feature.draft.opus.md), [spear-types](spear-types.feature.draft.opus.md), [mace-types](mace-types.feature.draft.opus.md) first.

## Idea

The user, 2026-12-29: the smith god's hammer belongs in a draft of relics (artifacts), and no relic stands among the basic weapons. The
Thunder axe and the Trident of the waves, first drafted as the tops of their ranges, moved here for the same reason.

## Decided (the user)

* Relics are apart from the basic ranges ([sword-types](sword-types.feature.draft.opus.md), [axe-types](axe-types.feature.draft.opus.md),
  [spear-types](spear-types.feature.draft.opus.md), [mace-types](mace-types.feature.draft.opus.md)): none of those lists holds one.
* The Sun hammer is a relic: the hammer of Kalvelis, the smith god who forged the sun.

## The relics

All numbers, powers and looks are the agent's proposals. Each stands above the best of its range.

| id | Name | Whose | Attack | Damage | Power | Look |
|---|---|---|---|---|---|---|
| `sun_hammer` | Sun hammer | Kalvelis, the smith | 20 | 1d6 | 2d6 fire a hit | a great blunt head of red gold, a sun's rays cut in its face, that glows at the edges; one-handed |
| `thunder_axe` | Thunder axe | Perkūnas, thunder | 20 | 1d9 | 2d6 air a hit | a double-curved blade inlaid with golden lightning, a haft of black oak; one-handed |
| `wave_trident` | Trident of the waves | Bangpūtys, sea and waves | 22 | 2d10 | 2d6 water a hit | green bronze, three tines like breaking waves, amber in the socket; two-handed, as spears are |

## Plan

* **One of each in a game**: never sold, never rolled (`treasure` 0), each lying in a place or given by a quest of its own.
* **A power of its own**: an item row gets an optional column for a fixed enchantment (`enchantments.tsv` has the four damages; new rows with 2d6
  and no `levels`, so none is rolled on plain items). No second, random one on top. The info box names it on the `Special:` line.
* **Unidentified** when found, at the highest difficulty (6). No rank needed to use one, only the skill.
* **Breaking**: a relic never breaks. **Selling**: no shop buys one, as a quest item, so that none is lost by a wrong click.
* **Models**: three in `tools/blender/models/items.py`, pictures by `tools/weapon_render.py`. They must stand out from every basic weapon at a glance.
* **The Leitis gear** is the best of its kind short of relics (design/items.md): `leitis_gear_test.cpp` leaves the relics out, by a flag of
  the row, not by name.
* **The magic sword** ([magic-sword](magic-sword.feature.draft.opus.md)) is a story of its own and stays the most powerful sword; there is no
  other relic among the swords.
* **Lore**: Kalvelis is new to the game: add him to game-lore.md (Baltic myth: the smith who forged the sun and hung it in the
  sky) and to the glossary, with "relic". The schools' patrons stay as they are.
* **Tests**: each relic above every basic weapon of its skill; never in `rollTreasure`, no shop's stock; its power on a hit and against a
  resistance; it does not break; saved and loaded with its power.

## Open questions (to refine with the user)

* Where each one lies, or which quest gives it. The proposals: the Thunder axe with the air proving grounds or under a struck oak; the
  Trident at the bottom of a lake or with the river pirates; the hammer with the nykštukai's smiths.
* All three belong to the old gods. Does a party on the Christian path find them too, or relics of its own (a saint's mace, say)?
* Does a relic have a price beside its power, as MM's had (Might up, Speed down)? As drafted: none.
* More kinds later: a bow, a dagger, a staff, armour?

## Play-test

* `tests/play/relic-weapons.txt`: a party of a master each in Mace, Axe and Spear with a chest of the three, unidentified, and a monster
  to strike. The info box names the power, a hit names its damage; a smith refuses to buy one.
