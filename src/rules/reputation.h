#ifndef REPUTATION_H
#define REPUTATION_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// The party's reputation with each faction (plan reputation, design.md Reputation): one number a faction
// (Party::standing), shared by all its regions (region.map's `faction`), 0 at the start. Quests, donations, attacks on
// its people and the path choice move it; it moves the prices in its shops, and at Hated its people attack the party.
// An empty faction (a map of nobody's): 0, and nothing changes it. GL-free; tests/unit/reputation_test.cpp.

constexpr int REPUTATION_MAX = 50; // it stays within -this and this
constexpr int REPUTATION_QUEST = 3; // a quest without a `reputation` cell, with the faction of the land it was given in
constexpr int REPUTATION_ATTACK = -20; // a map's peaceful people attacked: once, all of them turn (one incident)
constexpr int REPUTATION_SACRED = -10; // an animal killed in a sacred forest, with the Balts
constexpr int REPUTATION_PATH = 20; // the path choice: up with its side, down with the other
constexpr std::string_view BALTIC = "baltic", GERMANIC = "germanic"; // factions.tsv ids the rules name

enum class Band : std::uint8_t { Hated, Unfriendly, Neutral, Friendly, Liked };
// Hated -25 or below, Unfriendly to -6, Neutral to 5, Friendly to 24, Liked 25 or above.
[[nodiscard]] Band bandOf(int points);
[[nodiscard]] const char* bandName(Band band);

[[nodiscard]] int reputation(const Party& party, std::string_view faction);
[[nodiscard]] bool hated(const Party& party, std::string_view faction);
// Moves it by `by`; the message line's text: "Reputation with the Balts rises: Friendly" (its band now); empty when it
// did not move (no such faction, at its limit).
std::string changeReputation(const Tables& tables, Party& party, std::string_view faction, int by);
// The Stats page's: "Friendly (the Balts)"; "None here" for no faction.
[[nodiscard]] std::string reputationText(const Tables& tables, const Party& party, std::string_view faction);

// Whether attacking this walker is nobody's concern (plan guards-fight-alone): one who fights as an outlaw
// (monsters.tsv) fights alone, at no cost; for anybody else the whole map turns (REPUTATION_ATTACK).
[[nodiscard]] bool isOutlaw(const Tables& tables, const NpcRow& walker);
// This walker of `faction`'s map attacked: who turns on the party, and the reputation lost (its message; empty: none).
struct WalkerAttacked {
	bool alone = false; // an outlaw: the others walk on, and the map does not remember it
	std::string message;
};
WalkerAttacked walkerAttacked(const Tables& tables, Party& party, std::string_view faction, const NpcRow& walker);

// The faction's prices: this percent better (below 0 worse), 1 a point up to MAX_REPUTATION_PRICE (PriceTerms,
// shops.h).
constexpr int MAX_REPUTATION_PRICE = 25;
[[nodiscard]] int reputationPrice(const Party& party, std::string_view faction);

// Donations: within a window of DONATION_DAYS from its first one, point N costs 2^N donations more (point 1 after 2,
// 2 after 6, 3 after 14, 10 after 2046), DONATION_POINTS at most; the next one after it starts a new window.
constexpr int DONATION_DAYS = 91; // three months
constexpr int DONATION_POINTS = 10;
[[nodiscard]] int donationPoints(int donations);
// One donation given at `now` (game minutes); changeReputation's text when it brought a point.
std::string donated(const Tables& tables, Party& party, std::string_view faction, double now);

// The third tier's choice (Path): Light, the Christian: up with the Order, down with the Balts; Dark, the pagan: the
// other way round. choosePath (party_path.h) calls it. A message each.
std::vector<std::string> pathChosen(const Tables& tables, Party& party, Path path);

#endif
