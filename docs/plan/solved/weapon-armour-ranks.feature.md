# What the ranks of the weapon and armour skills do

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs nothing first.

## Idea

Found by the skill audit ([skills-audit.md](../../skills-audit.md)): the rank of the twelve weapon and armour skills does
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
| mace | damage + L | pierces armour | damage + L again |
| staff | armour class + L | damage + L | damage + L again |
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
* **Mace and staff** (decided while building): no monster can be stunned yet, and a master pays 2000 gold, so the ranks do
  something now; plan [monster-conditions](../monster-conditions.feature.draft.opus.md) adds its stun and hold on top.
* The hand (decided while building): dropped on the doll, a second weapon goes to the hand the pointer is nearer to.
* A rank cannot fall, but `class` in a script can lower it: an item no longer allowed stays worn (nothing falls off).
* **Two arrows**: one action, two missiles, each its own roll to hit and damage; at a free shot too, 3 degrees apart.
* **Physical damage cut**: `characterResistance` returns for `DamageType::Physical` the worn body armour's percent (33,
  25, 50), `damageCharacter` applies it. The shield's half: in `landOnCharacter`, before the resistance.
* The worn piece counts, a broken one gives nothing (`workingRow`). Skill without its item worn gives nothing.
* Pure functions in a new `src/rules/weapon_ranks.*` (GL-free), called by character_stats and combat.
* The teachers' tiles show the skill's text on a right-click too (`lessonInfo`).
* Texts: `skills.tsv` `text` of the twelve says what each rank does, as Armsmaster's does. Axe and mace say today
  "adds to the damage", the code adds to the attack: say attack. The Stats page's info boxes name each new part; a
  physical cut gets its line in the armour class box.
* design.md Party, Skills: the table above.

## Balance

Before and after, computed with the game's rules: the same character with every rank at normal against the ranks it can have
by then (5 to 6 skill points a level). Damage a second against armour class 13 (the wolves' leader), and the armour class:

| Character | Damage a second | Armour class |
|---|---|---|
| 5: fighter, sword or axe 4 expert, plate 4 expert | 3.4 to 3.7, 2.8 to 3.0 | 24 to 26 |
| 5: fighter, spear 4 expert, mail 4 expert | 2.9 to 4.0 | 13 to 15 |
| 5: missionary, mace 4 expert | 0.9 to 1.9 | 15 to 17 |
| 5: hunter, bow 4 expert | 0.9 to 1.0 | 11 to 13 |
| 10: champion, sword 7 master (a second sword for the shield), plate 4 expert | 3.8 to 6.9 | 24 to 21 |
| 10: champion, axe or spear 7 master with a shield | 3.1 to 6.2, 3.3 to 5.5 | 26 to 28 |
| 10: champion, plate 7 master first, sword 4 expert | 3.4 to 3.7 | 29 to 32, a quarter less damage |
| 10: cleric, mace 7 master | 1.1 to 3.6 | 15 to 17 |
| 10: tracker, bow 7 master | 1.8 to 4.2 | 11 to 13 |
| 10: elementalist, staff 7 master | 0.8 to 2.5 | 9 to 16 |
| 10: elementalist, two daggers 7 master | 0.5 to 4.6 | 9 |
| 15: champion, two swords 10 master, plate 6 expert | 4.1 to 8.0 | 26 to 24 |
| 15: champion, axe 7, plate 7 master, shield 6 expert | 3.1 to 6.2 | 32 to 38, a quarter less damage |
| 15: tracker, bow 10 master | 2.0 to 4.9 | 13 to 16 |

No monster was changed. Expert is a small step for the swift weapons, master about doubles the damage.

## Unit tests

`tests/unit/weapon_ranks_test.cpp`: each cell of the table at two levels, the floor of 30 % with Armsmaster on top, the
off hand refused below its rank, spear with shield at master and refused at expert, two missiles launched and two rolls,
pierce capped at half, the physical cut on a bite and on an arrow, a broken armour cuts nothing, normal unchanged.

## Play-test

* `tests/play/weapon-armour-ranks.txt`: Darius master in sword and heavy armour with two swords in his pack, a bow
  master Rūta, before the forest wolves in Pagirys.
* Drag Darius' second sword onto the right side of his figure: he takes it in his other hand; the Stats page shows more damage and says why.
* The bow looses two arrows a shot.
* The Skills page says what each rank does.
