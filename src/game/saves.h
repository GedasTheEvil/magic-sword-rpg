#ifndef SAVES_H
#define SAVES_H

// The game's save files (plan save-load): where they lie, a game written to a slot with its picture, a slot read back
// into a game to play. The file's format and the slots: src/rules/save_game.h, save_slots.h (GL-free).

#include "world_scene.h"
#include "../rules/game_state.h"
#include "../rules/save_game.h"
#include "../world/monster_row.h"
#include <memory>
#include <string>
#include <vector>

// The saves folder: the user's (savesPath), a scenario run's tests/out/<name>/saves.
[[nodiscard]] std::string SavesDir();

// The view as a slot shows it: a small RGB picture read back from the frame just drawn (before any screen over it).
struct SavePicture {
	static constexpr int WIDTH = 192, HEIGHT = 108;
	std::vector<unsigned char> rgb; // WIDTH x HEIGHT, top row first; empty: none
};
// The back buffer's w x h pixels, shrunk to WIDTH x HEIGHT (cut to 16:9 first).
[[nodiscard]] SavePicture GrabSavePicture(int w, int h);

// Writes `game` (the caller stores its map first: StoreMap) into `slot` of SavesDir, named `name`, its picture beside
// it. False (logged) when the file could not be written: the old one stays.
bool WriteSaveGame(
	const GameState& game,
	const World& world,
	int slot,
	const std::string& name,
	const SavePicture& picture
);
// The game a save file holds, ready to play (its map's folder found by its name, its fight's random stream seeded as
// a new game's; a scenario run's sky clear); null when it can't load (`error` says why). Its warnings are logged.
[[nodiscard]] std::unique_ptr<GameState>
ReadSaveGame(const SaveTables& tables, const std::string& path, std::string& error);

#endif
