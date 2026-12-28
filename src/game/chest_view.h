#ifndef CHEST_VIEW_H
#define CHEST_VIEW_H

// An open chest's screen (plan chest-screen): its wooden inside over the whole view, the things in it at their cells,
// the item the pointer drags, the info box, Exit; the party bar stays. What a click, a drag and Space do:
// src/rules/chest_screen.h.

#include "action_sounds.h"
#include "item_icons.h"
#include "item_info_view.h"
#include "screen.h"
#include "../core/scenario_script.h"
#include "../render/font.h"
#include "../rules/chest_screen.h"
#include "../rules/game_state.h"
#include "../world/tables_fwd.h"
#include <functional>
#include <vector>

class ChestScreen : public Screen {
  public:
	// `select` selects a member as the 1 to 4 keys do; `sounds` outlives it; `coins` plays the gold's sound.
	ChestScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		const ActionSounds& sounds,
		std::function<void(int)> select,
		std::function<void()> coins
	);
	// Who opens the map's chests and takes from them, the selected one first.
	[[nodiscard]] ChestOpener opener() const;
	// The map's chest `chest`, opened (ChestState::open).
	void open(int chest);
	// What is in it, to click by name (plan scenario-click-tile): its things by their items' ids, `gold`, `exit`.
	[[nodiscard]] std::vector<script::Tile> tiles(int windowW, int windowH) const;
	[[nodiscard]] int gold() const; // left in the open chest; -1: none is open
	[[nodiscard]] int items() const;

	[[nodiscard]] bool isOpen() const override { return inside_.chest() >= 0; }
	// A thing on the pointer stays in the chest.
	void close() override { inside_.close(); }
	[[nodiscard]] const char* name() const override { return "chest"; }
	// Escape or Exit closes it, Space takes all; 1 to 4 or a portrait select; a click takes a thing, a drag moves it or
	// gives it to a portrait; the right button identifies an item and holds its info box. It takes every event.
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }
	[[nodiscard]] bool ownsInfo() const override { return true; }

  private:
	const Tables& tables_;
	const PartyTables& partyTables_;
	GameState& game_;
	const ActionSounds& sounds_;
	std::function<void(int)> select_;
	std::function<void()> coins_;
	ChestScreenLayout layout_ = chestScreen();
	ChestInside inside_;
	mutable ItemPictures pictures_{MEDIA_DIR};
	ItemIcons icons_; // its textures go before the GL context
	ItemInfoFonts infoFonts_;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;

	void key(SDL_Scancode key);
	void leftDown(const SDL_Event& event, const ScreenContext& c);
	void tell(const ChestAct& act);
	void drawAmount(const ui::Rect& r, int amount);
	void drawInfo(const Item& item);
};

#endif
