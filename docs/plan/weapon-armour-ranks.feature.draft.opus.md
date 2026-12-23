# What the ranks of the weapon and armour skills do

Status: draft 2026-12-24, size M, needs nothing first.

## Idea

Found by the skill audit ([skills-audit.md](../skills-audit.md)): the rank of the twelve weapon and armour skills does
nothing. `meleeAttack`, `rangedAttack` and `armourClass` (`src/rules/character_stats.cpp`) read the level alone; an
expert pays 500 gold for nothing but the right to a knight's plate. MM7 gives each rank an effect of its own. May be
implemented without the user (2026-12-23: "drafts AND the implementation"); all numbers open to change.

## Plan

Level L is the one the effects read (`Character::skill`, the class's bonus counted). The normal rank stays: attack + L
(weapons), armour class + L (armour). Each rank adds to the ones before.

| Skill | Expert | Master | Grandmaster |
|---|---|---|---|
| sword | recovery: L speed points off | a second sword in the off hand | armour class + L |
| dagger | a dagger in the off hand | damage + L | damage + L again |
| axe | recovery: L speed points off | damage + L | pierces armour |
| spear | damage + L | a two-handed spear in one hand | armour class + L |
| mace | damage + L | stuns: plan monster-conditions | holds: plan monster-conditions |
| staff | armour class + L | stuns: plan monster-conditions | damage + L |
| bow | recovery: L speed points off | two arrows a shot | damage + L |
| crossbow | recovery: L speed points off | damage + L | pierces armour |
| light armour | skill's armour x 1.5 | x 2 | fire, air, water, earth resistance + L |
| medium armour | x 1.5 | x 2 | a third off physical damage |
| heavy armour | x 1.5 | x 1.5, a quarter off physical damage | half off physical damage |
| shield | x 1.5 | x 2 | half off a missile's damage |

* **Speed points** as Armsmaster's (`recoverySeconds`, `armsmasterSpeed`): 2 % each, they add up, never below 30 %.
* **Pierces armour**: the target's armour class counts 2 % less per level, at most half. No roll.
* MM7's dagger triples damage by chance: left out, design.md has no criticals (Combat, Hit and damage).
* MM7's expert armour removes a recovery penalty: this game has none (design.md Combat, Recovery), so the factor
  instead. Rounded down.
* **Off hand**: `canEquip` (`src/rules/character.cpp`) lets a one-handed sword (master) or dagger (expert) go to
  `Slot::OffHand`; today no weapon can, though `meleeAttack` already adds its dice. Its attack bonus counts too; the
  recovery is the slower weapon's. A shield takes the place, as now. The character screen's drop on the off hand follows.
* **One-handed spear**: `covers` of a two-handed item is read through one helper `coversFor(tables, c, item)` in
  `coveredBy`, `inTheWay` and `canEquip`; with master in spear it leaves out the off hand. The staff stays two-handed.
* A rank cannot fall, but `class` in a script can lower it: an item no longer allowed stays worn (nothing falls off).
* **Two arrows**: one action, two missiles, each its own roll to hit and damage; at a free shot too, 3 degrees apart.
* **Physical damage cut**: `characterResistance` returns for `DamageType::Physical` the worn body armour's percent (33,
  25, 50), `damageCharacter` applies it. The shield's half: in `landOnCharacter`, before the resistance.
* The worn piece counts, a broken one gives nothing (`workingRow`). Skill without its item worn gives nothing.
* Pure functions in a new `src/rules/weapon_ranks.*` (GL-free), called by character_stats and combat.
* Texts: `skills.tsv` `text` of the twelve says what each rank does, as Armsmaster's does. Axe and mace say today
  "adds to the damage", the code adds to the attack: say attack. The Stats page's info boxes name each new part; a
  physical cut gets its line in the armour class box.
* design.md Party, Skills: the table above.

## Unit tests

`tests/unit/weapon_ranks_test.cpp`: each cell of the table at two levels, the floor of 30 % with Armsmaster on top, the
off hand refused below its rank, spear with shield at master and refused at expert, two missiles launched and two rolls,
pierce capped at half, the physical cut on a bite and on an arrow, a broken armour cuts nothing, normal unchanged.

## Play-test

* `tests/play/weapon-armour-ranks.txt`: Darius master in sword and heavy armour with two swords in his pack, a bow
  master Rūta, before the forest wolves in Pagirys.
* Darius takes the second sword in his other hand; the Stats page shows more damage and says why.
* The bow looses two arrows a shot.
* The Skills page says what each rank does.
