#ifndef AFFLICTIONS_H
#define AFFLICTIONS_H

#include "character.h"
#include "party_tables.h"
#include "../core/rng.h"
#include "../world/tables.h"
#include <string>
#include <vector>

// How monsters give a character a condition and what the conditions do (plan party-conditions, design.md Party,
// Conditions). The numbers: conditions.tsv (`resist`, `drain`, `every`, `fumble`) and monsters.tsv's `inflicts`. Rest:
// rest.h; the attacks and casts they stop: combat.h's chooseBlow, magic.h's canCast, fight_state.cpp. GL-free;
// tests/unit/afflictions_test.cpp.

// The percent chance a landed hit of the monster gives `c` its condition: its `inflicts`, less the character's
// resistance to the condition's type (that percent of it); 0 when `c` has it already, is dead or stoned.
[[nodiscard]] int
inflictChance(const Tables& tables, const PartyTables& partyTables, const Character& c, const MonsterRow& row);
// The roll after a landed hit: the condition set at `now`; the message line's end ("; Eglė is diseased"), empty: none.
std::string inflict(
	const Tables& tables,
	const PartyTables& partyTables,
	Character& c,
	const MonsterRow& row,
	double now,
	Rng& rng
);

// Whether an action (a blow, a shot, a spell) of `c` comes to nothing: the highest `fumble` percent of its conditions.
// No roll without one.
bool fumbles(const PartyTables& partyTables, const Character& c, Rng& rng);

// The clock went from `from` to `to` (game minutes): each condition with a `drain` takes that much health every `every`
// minutes since it set in. It never takes the last point: a long rest or journey kills no one.
void drainConditions(const PartyTables& partyTables, Party& party, double from, double to);

// The herb woman's cure (buildings.tsv `cure`): weak, poisoned and diseased off every member not dead or stoned; the
// health stays. The temple's healing: temple.h.
[[nodiscard]] bool needsCure(const Party& party);
bool cureParty(Party& party, int price); // false, and nothing done: nobody needs it or the gold is short

#endif
