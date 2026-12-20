# Weapon enchantments of Fire and of Frost add no damage on a hit

Status: draft 2026-12-20, size S, needs nothing first.

## Repro

1. A play script or scenario gives a character a sword `of_fire` (identified) and puts a rat in reach.
2. Hit the rat.

## Expected

The enchantment adds its fire damage (the effect `damage_fire`, its amount) to the hit, cut by the monster's fire
resistance, as [design.md](../design.md#items) promises ("Long sword of Fire"); `of_frost` the same with water.

## Actual

Only the weapon's physical dice: `Effect::Damage*` is read only for the item's text (`src/world/tables.cpp`
`weaponOnly`, `src/rules/item.cpp`); `combat.cpp` and `fight_state.cpp` never apply it.

## Fixed when

* A test that names the plan fails before the fix and passes after it.
* An unidentified weapon adds nothing (its magic does not work until identified).
* The added damage is a separate part of the hit, its type's resistance applied to that part only.

## Play-test

* A play script with a sword of Fire against rats: the hits deal more, the message shows it.
