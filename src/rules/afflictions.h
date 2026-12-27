#ifndef AFFLICTIONS_H
#define AFFLICTIONS_H

#include "character.h"
#include "party_names.h"
#include "../core/rng.h"
#include "../world/tables_fwd.h"
#include <string>
#include <vector>

// How monsters give a character a condition and what the conditions do (plan party-conditions, design.md Party,
// Conditions). The numbers: conditions.tsv (`resist`, `drain`, `every`, `fumble`, `wears`) and monsters.tsv's
// `inflicts`. Rest: rest.h; the attacks and casts they stop: combat.h's chooseBlow, magic.h's canCast, fight_state.cpp.
// GL-free; tests/unit/afflictions_test.cpp.

// The percent chance a monster's landed hit gives `c` its condition (its row's `inflicts`, a spell's `shotInflicts`),
// less the character's resistance to the condition's type (that percent of it); 0 when `c` has it already, is dead or
// stoned.
[[nodiscard]] int
inflictChance(const Tables& tables, const PartyTables& partyTables, const Character& c, const Inflicts& gives);
// The roll after a landed hit: the condition set at `now`; the message line's end ("; Eglė is diseased"), empty: none.
std::string inflict(
	const Tables& tables,
	const PartyTables& partyTables,
	Character& c,
	const Inflicts& gives,
	double now,
	Rng& rng
);

// Whether an action (a blow, a shot, a spell) of `c` comes to nothing: the highest `fumble` percent of its conditions.
// No roll without one.
bool fumbles(const PartyTables& partyTables, const Character& c, Rng& rng);

// The clock went from `from` to `to` (game minutes): each condition with a `drain` takes that much health every `every`
// minutes since it set in. It never takes the last point: a long rest or journey kills no one. One that `wears` off is
// gone that many minutes after it set in (paralysed; plan monster-spells).
void drainConditions(const PartyTables& partyTables, Party& party, double from, double to);

// Plan magic-expert-effects. Slow Mending (SpellEffect::Regen): from `from` to `to`, at every full REGEN_MINUTES of the
// clock while the buff lasts, its amount of health back, never past the maximum; not on the dead or stoned. Mana the
// same (SpellEffect::RegenMana, plan alchemy-grey). Of several buffs (the spell, a Potion of slow healing) the
// strongest.
constexpr int REGEN_MINUTES = 10;
void regenerate(Party& party, double from, double to);
// A haste (SpellEffect::Haste) over at `now`, before expireBuffs takes it off: each who had it is weak from its end,
// unless a rest's length ago (on the road: slept off). The message line's text; empty: nobody.
std::string tireHasted(Party& party, double now);

// The herb woman's cure (buildings.tsv `cure`): weak, poisoned and diseased off every member not dead or stoned; the
// health stays. The temple's healing: temple.h.
// Plan magic-master-self: whoever died since the last call (no time noted yet, an older save's too) died `now`.
void stampDeaths(Party& party, double now);
[[nodiscard]] bool needsCure(const Party& party);
bool cureParty(Party& party, int price); // false, and nothing done: nobody needs it or the gold is short

#endif
