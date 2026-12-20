# One damage path to characters, resistance by damage type, monster-cast missiles, spells out of fight_state

Status: solved 2026-12-20. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

* Monster hits call `loseHealth` directly (`FightState::bite`, `fight_state.cpp`); `currentResistance`
  (`character_stats.cpp:75`) is read only by the Stats page, so a character's resistances and the Fire/Water
  Resistance buffs are "points, not yet a rule". Fine while monsters only bite (physical), but
  [monster-spells](../monster-spells.feature.draft.opus.md), [light-path-resistances](../light-path-resistances.feature.draft.opus.md),
  magic-expert's Air/Earth Resistance and [traps-secret-doors](../traps-secret-doors.feature.draft.opus.md) all need it.
* Two resistance models: characters 6 by `Resistance` (`party_tables.h`), monsters 11 by `DamageType` (`tables.h`);
  school to resistance by a ternary chain (`character_stats.cpp`), school to damage type by a switch (`magic.cpp`).
* `Missile` (`fight_state.h`) is party to monster only (`member`, monster `target`); `cast()` reads
  `party->members[member]`.
* The spell code (cast, castSparks, castTremor, castTurnUndead, flySpell, flySpark, ~250 lines) shares
  `fight_state.cpp` (765 lines) with melee, loot and memory. `castOnParty` (`magic.cpp`) is 105 lines, CCN 32.

## Plan

* `int damageCharacter(tables, c, DamageType, amount, rng)`: the one entry for bites, later monster spells and traps;
  applies the resistance rule (physical: no resistance, as today).
* Character resistances looked up by `DamageType` (types a character has no resistance for read 0); one `constexpr`
  school → damage type → resistance table replacing the switch and the ternary.
* `Missile` gets a caster variant (party member or monster); a monster missile lands on a character through
  `damageCharacter`. No monster casts yet (that is monster-spells).
* Spell casting moves to `src/rules/fight_spells.cpp`; `castOnParty` split into one small function per effect; the
  cure effects folded into one `cure` effect with a `condition` column in `spells.tsv` (Cure Poison then is a row).
* No behaviour change: monster bites deal the same damage; balance numbers unchanged (`tools/balance`).

Benefits: monster-spells, light-path-resistances, magic-expert/master/grandmaster/light-dark, traps-secret-doors,
free-shot (a missile with no target).
