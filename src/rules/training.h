#ifndef TRAINING_H
#define TRAINING_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <optional>
#include <string>

// Training (plan training-hall; design.md Party, Levels at a training hall), MM's way: experience piles up, a
// training hall's master (a person whose talk has `trains MAX`, talk.h) trains a character's next level for gold, up
// to MAX. A level brings skill points (5 + the new level / 10, MM6's) and the class's health and mana gains (the
// maxima follow the level, character.h); the current health and mana rise by as much. One level a click, or the whole
// party side by side (plan travel-training-heal). Training takes days (trainingDays), and the party rests meanwhile:
// full health and mana, weak goes (restOnTheWay, rest.h). The clock and the drains of those days are the caller's
// (passServiceTime, world_update.h), which rests the party once more after them.
// GL-free; tests/unit/training_test.cpp.

// Gold a level: training from level L to L + 1 costs TRAINING_PRICE x L.
constexpr int TRAINING_PRICE = 50;
[[nodiscard]] constexpr int trainingPrice(int level) { return TRAINING_PRICE * level; }
// The days training from level L to L + 1 takes: 1 below level 15, 2 below 30, 3 from then on.
[[nodiscard]] constexpr int trainingDays(int level) { return level < 15 ? 1 : level < 30 ? 2 : 3; }
// The party trains together for less: this percent off the single levels' prices.
constexpr int PARTY_TRAINING_DISCOUNT = 5;
// The skill points a character gets on reaching `level`.
[[nodiscard]] constexpr int skillPointsAt(int level) { return 5 + level / 10; }
// All it got from level 1 up to `level`.
[[nodiscard]] int skillPointsBy(int level);
// The skill points between two states of a character: what raising each skill of `from` to its level in `to` costs
// (skillRaiseCost); a skill's first level comes from a teacher, for gold.
[[nodiscard]] int skillPointsBetween(const Character& from, const Character& to);

// Why member `member` can or cannot train its next level with a master who trains up to `maxLevel`: NoOne (no such
// member), Unable (not conscious, character.h), Cap (at maxLevel or above), Experience (short of experienceFor the
// next level), Gold (short of its price). Checked in that order.
enum class TrainCheck : std::uint8_t { Ok, NoOne, Unable, Cap, Experience, Gold };
[[nodiscard]] TrainCheck canTrainLevel(const Party& party, int member, int maxLevel);
// Trains it if canTrainLevel allows it: the price leaves the purse, the level goes up, the skill points come, the
// maxima are set again (with the gear) and the current health and mana rise by what they rose. What it said.
TrainCheck trainLevel(const Tables& tables, const PartyTables& partyTables, Party& party, int member, int maxLevel);
// The whole party's training side by side: the level they all reach, the price (the single levels' less the discount,
// rounded down) and the days (the longest member's levels, not the total).
struct PartyTraining {
	int level = 0;
	int price = 0;
	int days = 0;
};
// None unless every member can train a level now, gold aside (conscious, below maxLevel, enough experience). The level
// is the highest all of them reach with their experience, at most maxLevel; one at or above it gains none.
[[nodiscard]] std::optional<PartyTraining> partyTraining(const Party& party, int maxLevel);
// Trains the party if partyTraining offers it and the purse holds the price: nothing in part. What was done.
std::optional<PartyTraining>
trainParty(const Tables& tables, const PartyTables& partyTables, Party& party, int maxLevel);
// Its tile, "Train party up to level 5 for 950", and the message line after it.
[[nodiscard]] std::string trainPartyTitle(const PartyTraining& t);
[[nodiscard]] std::string trainPartyText(const PartyTraining& t);
// The message line's text, after trainLevel (Ok: the level reached): "Eglė trains to level 3 for 100 gold: 5 skill
// points, the party is rested", "Eglė needs 3000 experience for level 3: has 2100", "Eglė is level 10: no one here
// trains past it", "Training Eglė to level 3 costs 100 gold: the party has 40", "Eglė cannot train now".
[[nodiscard]] std::string trainText(const Party& party, int member, TrainCheck check);
// The master's tile for the member (plan talk-tile-icons), after canTrainLevel: "Train to level 3 for 100" (Ok, Gold),
// "1855 XP needed for level 4" (still missing), "Can't train above level 10", "Eglė cannot train now".
[[nodiscard]] std::string trainTitle(const Party& party, int member, int maxLevel, TrainCheck check);
// Their offer under the greeting: "I train anyone up to level 10, for 50 gold a level they have.".
[[nodiscard]] std::string trainOffer(int maxLevel);

#endif
