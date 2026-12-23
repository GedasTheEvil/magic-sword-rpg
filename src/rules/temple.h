#ifndef TEMPLE_H
#define TEMPLE_H

#include "character.h"
#include <cstdint>
#include <string>

// A church's and a temple's services (plan church-temple, design.md Buildings), both faiths alike: healing the whole
// party and a donation, each for the building's fixed price (buildings.tsv `heal`, `donate`). No membership, no shared
// tongue needed. GL-free; tests/unit/temple_test.cpp.

// Whether anyone lacks health or has a condition.
[[nodiscard]] bool needsHealing(const Party& party);

enum class HealCheck : std::uint8_t { Ok, Healthy, Gold };
[[nodiscard]] HealCheck canHeal(const Party& party, int price);
// The gold taken, every member at full health with no condition, the dead and the stoned too (MM's temple); mana stays.
// Nothing happens unless canHeal says Ok, which it returns.
HealCheck healParty(Party& party, int price);
// The tile's title: "Heal the party for 50"; "Nobody needs healing".
[[nodiscard]] std::string healTitle(int price, HealCheck check);

// Takes the donation from the purse; false when it is short. What it does for the party's
// name: donated (reputation.h).
bool donate(Party& party, int price);
[[nodiscard]] std::string donateTitle(int price); // "Donate 50"

#endif
