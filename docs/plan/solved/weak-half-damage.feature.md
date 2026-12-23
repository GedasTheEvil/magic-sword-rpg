# A weak character does half damage, spells too

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-22, size S, needs nothing first.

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

Afraid, poisoned and the rest stay with [party-conditions](party-conditions.feature.md).

## As built

* `dealtDamage` in `rules/combat.*`; `rollBlowDamage` and `rollEnchantmentDamage` apply it themselves (so every caller,
  `fight_state.cpp`'s two, gets it), `fight_spells.cpp` wraps the bolt, sparks, tremor and Turn Undead's burn.
* Each part of a hit (physical, each enchantment, each oil) is halved by itself, so each keeps at least 1 (the agent's
  choice).
* The Stats page's two damage rows: the halved range in the lowered tone; their info box ends "Halved: weak" (the
  agent's addition).
* Unit tests: `combat_test.cpp`, `fight_state_test.cpp`. Scenarios `weak-half-damage` (the Stats page) and
  `weak-half-damage-fight` (hits in the bat cave: cheap to draw, the outdoor test region ran past the time limit).

## Play-test

* `bin/game --play tests/play/weak-half-damage.txt`: the party weak, giant rats ahead. Darius's Stats page shows the
  lower damage in red; Q and Z hit for about half.
* Bruno's Cure Weakness (3, C, Body) on a member, or a rest away from the rats: the damage is back.
