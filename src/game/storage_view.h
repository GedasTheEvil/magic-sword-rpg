#ifndef STORAGE_VIEW_H
#define STORAGE_VIEW_H

// The storage chest in the fort's dwelling (plan fort-buildings): the chest left, the selected one's pack right, the
// thing the pointer drags, the info box, Exit; the party bar stays. What a click and a drag do: src/rules/storage.h.

#include "action_sounds.h"
#include "item_icons.h"
#include "item_info_view.h"
#include "screen.h"
#include "../core/scenario_script.h"
#include "../render/font.h"
#include "../rules/game_state.h"
#include "../rules/storage.h"
#include "../world/tables_fwd.h"
#include <functional>
#include <vector>

class StorageScreen : public Screen {
  public:
	// `select` selects a member as the 1 to 4 keys do; `sounds` outlives it.
	StorageScreen(
		const Tables& tables,
		const PartyTables& partyTables,
		GameState& game,
		const ActionSounds& sounds,
		std::function<void(int)> select
	);
	void open();
	// What a script can click by name: the chest's things (`chest:ID`), the pack's (`pack:ID`), `exit`.
	[[nodiscard]] std::vector<script::Tile> tiles(int windowW, int windowH) const;

	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override; // a thing on the pointer goes back
	[[nodiscard]] const char* name() const override { return "storage"; }
	// Escape or Exit closes it; 1 to 4 or a portrait select whose pack shows; it takes every event.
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
	StorageLayout layout_ = storageScreen();
	StorageDrag drag_;
	bool open_ = false;
	mutable ItemPictures pictures_{MEDIA_DIR};
	ItemIcons icons_; // its textures go before the GL context
	ItemInfoFonts infoFonts_;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;

	[[nodiscard]] int member() const;
	void choose(int wanted);
	void leftDown(const SDL_Event& event, const ScreenContext& c);
	void leftUp(const SDL_Event& event, const ScreenContext& c);
	void drawGrid(const ui::Rect& grid, const InventoryGrid& items, bool chest, const ScreenContext& c, bool pointed);
};

#endif
