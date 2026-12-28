#ifndef BALANCE_PARTY_H
#define BALANCE_PARTY_H

#include "../../src/rules/character.h"
#include "../../src/world/tables_fwd.h"
#include "../../src/world/tsv.h"

// The yardstick party of bin/balance and bin/fightsim's --level: the default four at `level`, its skill points spent in
// turn on weapon, armour, shield and bodybuilding, wearing the best an unranked skill allows of the pieces worth at
// most `gear` gold a level. No spells, no enchantments, no promotion.

constexpr int DEFAULT_GEAR = 30; // gold a piece may be worth, a level

[[nodiscard]] inline double mean(const Dice& d) { return (d.min() + d.max()) / 2.0; }
[[nodiscard]] Party partyAt(const Tables& tables, const PartyTables& partyTables, int level, int gear);

#endif
