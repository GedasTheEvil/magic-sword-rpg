# A weak character does half damage, spells too

Status: draft 2026-12-22, size S, needs nothing first.

## Idea

Today weak (a journey short of food, plan coach) only shows on the face. The user, 2026-12-22: a weak character does
only half damage, spells included.

## Plan

* One rule in `rules/combat.*` (`dealtDamage(const Character&, int amount)`): with `Condition::Weak` half, rounded down,
  at least 1 of what was at least 1; else the amount as it is.
* Everything a weak character deals to a monster goes through it, once, before the monster's resistance:
  * blows and shots, a shot at nothing too (`fight_state.cpp`: `rollBlowDamage`, twice);
  * the weapons' enchantments and oils (`rollEnchantmentDamage`), the Wasting oil's drain too (the agent's default);
  * spells (`fight_spells.cpp`, each `rollAmount` that is damage: the bolt, each spark, the tremor, Turn Undead's burn).
* The condition when the blow lands or the shot or spell leaves counts, not when the missile hits.
* Not halved: healing, buffs, a spell's length, the hit chance, the recovery, the mana cost (`castOnParty` untouched).
* The Stats page: the damage range shown is the halved one while weak, in the page's colour for a lowered number, so
  the player sees why. The condition's name stays as it is.
* No new save data: the condition is saved already.
* Unit tests: the rule (odd, 1, 0), a weak character's blow, shot, enchantment, bolt, sparks and tremor against the same
  rolls (same `Rng` seed) when fit; a heal unchanged; cured (Cure Weakness, a rest) back to full.

Afraid, poisoned and the rest stay with [party-conditions](party-conditions.feature.draft.opus.md).

## Play-test

* `bin/game --play tests/play/weak-half-damage.txt`: the party weak (`condition N weak`), a monster ahead. The Stats page shows the lower damage; Q and Z hit for about half.
* Cure Weakness (or a rest): the damage is back.
