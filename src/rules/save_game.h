#ifndef SAVE_GAME_H
#define SAVE_GAME_H

// A save game's file (plan save-load, docs/development.md Save games), GL-free: text, one tagged line per thing saved,
// its fields apart by tabs, so a later build reads an older file (a tag it lacks keeps its default) and an older build
// skips a newer tag (logged, never a failure). Enums by name, table rows by id, map things by their stable key
// (development.md, Saved data). The head (SaveHead) comes first, so a slot list reads it alone; the last line is END,
// so a cut file is caught.
//
// Saved: the party (every character whole: stats, skills, conditions, items worn and in the grid with a potion's
// power and a weapon's coat, awards, spells, buffs; the purse, food, quests, the reputations, the path, what the shops
// sold of which week's stock, the party's buffs, the hired help and the followers: plan hirelings,
// the month's bounties: plan monthly-bounties, the notes: plan party-notes), the selected one,
// the map, the place and the look, the clock, the play time, each map's state (kills and what the corpses carry,
// villagers provoked, forage picks, the explored grid, the movers) and the talk's random stream. Not saved, started
// anew on a load: the brewing's random stream, the map's living monsters (back at their places: the kills kept), the
// missiles, the recoveries, turn mode (off), the party's fall and the forced sky. tests/unit/save_game_test.cpp.

#include "game_state.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include "../world/monster_row.h"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// The format's version: the first line's number. A new tag needs no new version (an old file lacks it: its default);
// a changed meaning of an old tag does.
constexpr int SAVE_VERSION = 1;

// What a slot shows of a save without reading it all.
struct SaveHead {
	int version = SAVE_VERSION;
	std::string name; // the player's (defaultSaveName)
	std::string map; // the map's name (game.mapDir's last part)
	std::string title; // what the map is called on screen
	std::int64_t savedAt = 0; // seconds since 1970 (the wall clock)
	double played = 0.0; // GameState::played
	double minutes = 0.0; // the game's clock (GameTime::minutes)
	std::array<int, PARTY_SIZE> portraits{}; // Character::portrait, by member
};

// What a load checks the file against: an item, a spell, an award or a quest the tables no longer have is dropped (a
// warning), a class they lack breaks the save; the items' cells from their pictures under mediaDir.
struct SaveTables {
	const Tables& tables;
	const PartyTables& partyTables;
	std::string mediaDir;
};

// The whole file. The game's maps must be stored first (StoreMap): the map the party is on writes its part on leaving.
[[nodiscard]] std::string writeSave(const GameState& game, const SaveHead& head);
// The head alone; false when the text is no save game (its first line).
[[nodiscard]] bool readSaveHead(std::string_view text, SaveHead& head);
// The game a save holds, what starts anew as a new game's (a fight's random stream seeded 1: the caller reseeds it).
// Null when it is broken (`error` says why: not a save, cut short, a bad number, a member or the map missing, a class
// unknown); a line skipped or a thing dropped adds a warning.
[[nodiscard]] std::unique_ptr<GameState> readSave(
	std::string_view text,
	const SaveTables& tables,
	SaveHead& head,
	std::vector<std::string>& warnings,
	std::string& error
);

#endif
