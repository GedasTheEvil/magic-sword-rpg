#ifndef NOTES_VIEW_H
#define NOTES_VIEW_H

// The notes' screen (plan party-notes; its lines and layout: src/rules/notes_screen.h): N or the party bar's button
// opens it for a party that can read, on the tab last shown; N, Escape or Close closes it. A tab shows its section, the
// wheel scrolls it, the right button held on a quest shows its longer text. A full screen that holds the world still.

#include "screen.h"
#include "../render/font.h"
#include "../rules/game_state.h"
#include "../rules/notes_screen.h"
#include "../world/tables_fwd.h"
#include <map>
#include <string>

class NotesScreen : public Screen {
  public:
	NotesScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		const std::map<std::string, Talk>& talk,
		const GameState& game
	);
	// Opens it; with nobody who reads only the message line says so.
	void open();
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override { open_ = false; }
	[[nodiscard]] const char* name() const override { return "notes"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }
	[[nodiscard]] bool ownsInfo() const override { return true; }

  private:
	[[nodiscard]] NotesLayout layout() const;
	void leftClick(const ui::Point& p);

	const Tables& tables_;
	const PartyTables& partyTables_;
	const std::map<std::string, Talk>& talk_;
	const GameState& game_;
	bool open_ = false;
	NotesTab tab_ = NotesTab::Quests;
	int scroll_ = 0;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
};

#endif
