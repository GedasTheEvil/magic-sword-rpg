#ifndef SAVE_SLOTS_H
#define SAVE_SLOTS_H

// The save games' files (plan save-load), GL-free: SAVE_SLOTS slots and the quick save (F5, F9) in the saves folder of
// the user's data dir, each `slotN.sav` with its picture `slotN.png` beside it (the view when it was saved); the
// list the menu's Load and Save pages show; a file written whole or not at all; whether there is progress a New game,
// an Exit or a Load would lose. tests/unit/save_slots_test.cpp.

#include "save_game.h"
#include "../world/monster_row.h"
#include <ctime>
#include <memory>
#include <string>
#include <vector>

constexpr int SAVE_SLOTS = 10;
constexpr int QUICK_SLOT = SAVE_SLOTS; // the quick save's slot number, after the others
// More play than this since the last save or load is progress a New game, an Exit or a Load asks before losing.
constexpr double UNSAVED_SECONDS = 3.0;

// The saves folder: $XDG_DATA_HOME/magic-sword-rpg/saves/, else ~/.local/share/magic-sword-rpg/saves/ (either null or
// empty: not set); empty when neither is set.
[[nodiscard]] std::string savesPath(const char* xdgDataHome, const char* home);
// A slot's file in `dir` (0 to SAVE_SLOTS - 1: slot1.sav to slot10.sav; QUICK_SLOT: quicksave.sav), and its picture's.
[[nodiscard]] std::string slotFile(const std::string& dir, int slot);
[[nodiscard]] std::string slotPicture(const std::string& dir, int slot);

// A slot as a list shows it.
struct SlotInfo {
	int slot = 0;
	std::string path;
	bool used = false; // its file is there
	bool broken = false; // there, but no save game's head: "can't load"
	SaveHead head;
};
// The slots in `dir`: for Load the used ones and the quick save, newest first; for Save the SAVE_SLOTS slots in
// order, the empty ones too (the quick save not among them).
[[nodiscard]] std::vector<SlotInfo> listSlots(const std::string& dir, bool saving);

// What a slot says: its name ("Empty", "Can't load"), and below it the map, the game's day and clock, the play time
// and the wall clock's date it was saved ("Pagirys, day 3 14:05", "played 1:02, saved 2026-12-20 18:30").
[[nodiscard]] std::string slotName(const SlotInfo& slot);
[[nodiscard]] std::string slotPlace(const SaveHead& head);
[[nodiscard]] std::string slotTimes(const SaveHead& head);
// A new save's name, the player may change it: the map's title and the wall clock's date ("Pagirys 2026-12-20
// 18:30").
[[nodiscard]] std::string defaultSaveName(const std::string& title, std::time_t now);

// Writes `path` through `path`.tmp renamed over it (its folder made): a failed or cut write leaves the old file as it
// was (dungeon-crawl's plan save-load-safety). False when it could not be written.
[[nodiscard]] bool writeFileSafely(const std::string& path, const std::string& text);
// The whole file; false when it cannot be read.
[[nodiscard]] bool readWholeFile(const std::string& path, std::string& text);
// A save file read whole (readSave); null, `error` saying why, when it cannot be read or is broken.
[[nodiscard]] std::unique_ptr<GameState>
loadSaveFile(const std::string& path, const SaveTables& tables, std::vector<std::string>& warnings, std::string& error);

// Whether there is progress since the last save or load (the play time then: `savedAt`).
[[nodiscard]] constexpr bool unsavedProgress(double played, double savedAt) {
	return played - savedAt > UNSAVED_SECONDS;
}

#endif
