#ifndef BATHHOUSE_H
#define BATHHOUSE_H

#include "character.h"
#include <cstdint>
#include <string>

// A bathhouse's service (plan pirtis, design.md Links, Bathhouse), any people's: a steam bath for the whole party at
// the building's fixed price (buildings.tsv `steam`). No shared tongue needed. GL-free; tests/unit/bathhouse_test.cpp.

constexpr int STEAM_MINUTES = 2 * 60; // how long a bath takes: the caller passes it on the clock

// Whether a bath helps anyone: health to win back or weakness, on someone neither dead nor stoned; a diseased one's
// health only when they are unconscious (as a rest: rest.h).
[[nodiscard]] bool needsSteam(const Party& party);

enum class SteamCheck : std::uint8_t { Ok, Well, Gold };
[[nodiscard]] SteamCheck canSteam(const Party& party, int price);
// The gold taken; everyone not dead or stoned at full health (the diseased only awake) and no longer weak. Mana and
// every other condition stay: a rest's, the herb woman's, the church's. Nothing happens unless canSteam says Ok, which
// it returns.
SteamCheck steamParty(Party& party, int price);
// The tile's title: "Take a steam bath for 15"; "Nobody needs a steam bath".
[[nodiscard]] std::string steamTitle(int price, SteamCheck check);

#endif
