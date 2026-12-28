#ifndef BOUNTY_ROW_H
#define BOUNTY_ROW_H

#include "../core/rng.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>

// The month's bounties (plan monthly-bounties; the rules: bounties.h): a row of bounties.tsv and what the party keeps
// of them (Party::bounties).

// A monster that can come into a region, for a party whose lowest level is at least `level`.
struct BountyRow {
	std::string region; // the map's folder
	std::string monster; // a monsters.tsv row
	int level = 1;
	int line = 0;
};

// A region's bounty now. Offered: drawn, its giver names it; Taken: the monster stands on the map; Killed: the gold
// waits; Paid and Lapsed (not killed in time): the next month's comes.
enum class BountyStep : std::uint8_t { Offered, Taken, Killed, Paid, Lapsed };
constexpr std::array<const char*, 5> BOUNTY_STEP_NAMES = {"offered", "taken", "killed", "paid", "lapsed"};
struct Bounty {
	int month = 0; // the calendar month it was drawn in (bountyMonth); 0: none drawn yet
	std::string monster; // the monsters.tsv id
	BountyStep step = BountyStep::Offered;
	float x = 0.f, z = 0.f; // from Taken on: its place
	int lastDay = 0; // the clock's last day it stays
	std::string land; // the region's shown name...
	std::string place; // ...and where in it, as the giver said ("in the woods, some 250 paces to the north-east")
};

struct BountyBook {
	std::map<std::string, Bounty> regions; // by the map's folder
	int collected = 0, gold = 0; // the bounties paid so far, their gold
	Rng rng{23}; // which monster, and where
};

#endif
