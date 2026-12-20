# Monster condition timers instead of the ad hoc turned field

Status: solved 2026-12-20. Was: draft 2026-12-20, size S, needs nothing first.

## Problem

Turn Undead added `float Monster::turned` (`src/world/monsters.h`), read in ~9 places (`fight_state.cpp`,
`monsters.cpp`, `exploration.cpp`). [monster-conditions](../monster-conditions.feature.draft.opus.md) (slow, stun,
sleep, paralyse) added the same way means 4 more floats threaded through the AI, the fight and the info screen.
Character conditions are not reusable for monsters (bitset with game-minute times, severity, portrait faces, cure
rules: `party_tables.h`, `conditions.tsv`); monsters need real-second timers.

## Plan

* `enum class MonsterCondition {Turned}` with a names array; `std::array<float, MONSTER_CONDITIONS> Monster::timers`
  (seconds left); `turned` folded in.
* One query each: `bool canAct(const Monster&)`, `float speedFactor(const Monster&)`, `bool flees(const Monster&)`;
  `Monsters::update`/`think`, `strikers()` and the info screen use only these.
* Ticking in one place (`Monsters::update`).
* No behaviour change: Turn Undead works as before (its unit tests and scenario pass). monster-conditions then adds
  enum values and their effect in the queries.
