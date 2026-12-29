#ifndef STORAGE_H
#define STORAGE_H

#include "../core/ui_layout.h"
#include "../world/item_row.h"
#include "../world/tables_fwd.h"
#include "action_event.h"
#include "character_screen.h"
#include <optional>
#include <string>

// The storage chest in the fort's dwelling (plan fort-buildings, design/fort.md), GL-free: a grid as large as a pack
// (FortBook::storage), and beside it the pack of the selected one. A click sends a thing across, a drag puts it at a
// cell or on a portrait. Nothing of an item is lost in it. src/game/storage_view.h draws it;
// tests/unit/storage_test.cpp.

struct StorageLayout {
	ui::Rect picture; // the chest's (chest_screen.h's picture, smaller)
	ui::Rect chest, pack; // their grids, GRID_WIDTH x GRID_HEIGHT cells
	float cell = 0.f;
	ui::Rect title; // whose pack, over it
	ui::Rect exit; // under it
};
[[nodiscard]] StorageLayout storageScreen();

constexpr int FROM_STORAGE = -2; // HeldItem::member of a thing out of the storage chest

struct StorageAct {
	std::string text; // the message line; empty: none
	ActionEvent event;
};

// The drag, while the screen is open. What the pointer holds is out of its grid until it is let go.
class StorageDrag {
  public:
	[[nodiscard]] const std::optional<HeldItem>& held() const { return held_; }
	// The left button down on a thing of either grid. False: nothing there.
	bool press(const StorageLayout& layout, Party& party, int selected, float x, float y);
	void move(float x, float y);
	// Let go at (x, y), over a portrait or not (-1): across after a click, else where it was dropped; back where it was
	// when it does not fit there.
	StorageAct release(const StorageLayout& layout, const Tables& tables, Party& party, float x, float y, int portrait);
	// The screen closes, another one is selected: what is held goes back.
	void putBack(Party& party);
	// The cell its top left would take under (x, y), in the chest or the pack; none: neither.
	struct Cell {
		bool chest = false;
		int x = 0, y = 0;
	};
	[[nodiscard]] std::optional<Cell> over(const StorageLayout& layout, float x, float y) const;

  private:
	std::optional<HeldItem> held_;
	int pack_ = 0; // whose pack is beside the chest, as it was taken
	float pressX_ = 0.f, pressY_ = 0.f, travelled_ = 0.f;
};

#endif
