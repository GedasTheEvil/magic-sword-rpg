#ifndef CHEST_SCREEN_H
#define CHEST_SCREEN_H

#include "../core/ui_layout.h"
#include "action_event.h"
#include "character_screen.h"
#include "chests.h"
#include "inventory.h"
#include "../world/item_row.h"
#include "../world/tables_fwd.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The inside of an open chest (plan chest-screen, design/maps.md Chests), GL-free: where its things lie in a grid of a
// pack's cells, and what a click, a drag and the keys do with them. The content itself is ChestState's (chests.h). Its
// grid, the item on the pointer and the info box are the character's screen's (character_screen.h).
// src/game/chest_view.h draws it; tests/unit/chest_screen_test.cpp.

// The picture (media/textures/ui/<skin>/chest.png, tools/textures/ui.py) in pixels, ITEM_CELL_PIXELS a cell, and the
// grid's top left on it: the chest's floor.
constexpr int CHEST_PICTURE_W = 1040, CHEST_PICTURE_H = 736, CHEST_GRID_X = 72, CHEST_GRID_Y = 120;

struct ChestScreenLayout {
	ui::Rect picture;
	ui::Rect grid; // GRID_WIDTH x GRID_HEIGHT cells, row 0 at the top
	float cell = 0.f;
	ui::Rect exit; // the Exit button, right of the chest
	ui::Rect hint; // what Space does, over the button
};
[[nodiscard]] ChestScreenLayout chestScreen();

// The gold lies in the chest as an item: GOLD_ITEM, its `amount` the gold; no row of the item tables. Its row here has
// the picture by the amount: a few coins, a heap, a hoard.
constexpr const char* GOLD_ITEM = "gold";
constexpr int GOLD_HEAP_FROM = 100, GOLD_HOARD_FROM = 800;
[[nodiscard]] const ItemRow& goldRow(int amount);
[[nodiscard]] Item goldItem(int amount);
[[nodiscard]] inline bool isGold(const Item& item) { return item.id == GOLD_ITEM; }
// The row of a thing in a chest: the gold's, else the tables'; null: not there.
[[nodiscard]] const ItemRow* chestRow(const Tables& tables, const Item& item);
// The gold's info box: the amount, the hired help's share.
[[nodiscard]] ItemInfoBox goldInfo(const PartyTables& partyTables, const Party& party, int amount);

// Where a thing on the pointer goes when the button is let go.
enum class ChestDropOn : std::uint8_t {
	Nowhere, // back where it was
	Take, // a click: into the selected one's pack, else the next one's with room
	Portrait, // into that member's
	Grid, // laid at a cell of the chest
};
struct ChestDrop {
	ChestDropOn on = ChestDropOn::Nowhere;
	int x = 0, y = 0; // Grid
	int member = -1; // Portrait
};
// A press whose pointer went no farther than this before the release is a click (canvas units).
constexpr float CLICK_SLACK = 1.5f;
// `travelled`: how far from the press the pointer has been; `portrait`: the one under it, -1 none. `putIn`: whether the
// chest takes a thing out of a pack too (held.member not FROM_CHEST): a storage chest would, a find's does not.
[[nodiscard]] ChestDrop chestDrop(
	const ChestScreenLayout& layout,
	const HeldItem& held,
	float x,
	float y,
	int portrait,
	float travelled,
	bool putIn = false
);

// What an action on the screen did: the message line, what it lets hear, whether the screen closes.
struct ChestAct {
	std::string text;
	ActionEvent event;
	bool coins = false;
	bool close = false;
};

class ChestInside {
  public:
	using Cells = std::function<ItemCells(const ItemRow&)>;

	// Shows chest `chest`: the gold, then its items, each at the first free cell; one without room waits.
	void open(int chest, const ChestState& chests, const ChestOpener& by);
	// A thing on the pointer is still the chest's.
	void close() { *this = {}; }
	[[nodiscard]] int chest() const { return chest_; } // -1: closed
	[[nodiscard]] const InventoryGrid& grid() const { return grid_; }
	[[nodiscard]] const std::vector<Item>& waiting() const { return waiting_; }
	[[nodiscard]] const std::optional<HeldItem>& held() const { return held_; }
	[[nodiscard]] float travelled() const { return travelled_; }

	// The left button down on a thing: onto the pointer. False: nothing there.
	bool press(const ChestScreenLayout& layout, float x, float y);
	void move(float x, float y);
	// Let go at (x, y), over a portrait or not (-1).
	ChestAct
	release(const ChestScreenLayout& layout, float x, float y, int portrait, ChestState& chests, const ChestOpener& by);
	// Space: everything that finds room; closes when nothing is left.
	ChestAct takeAll(ChestState& chests, const ChestOpener& by);
	// The right button on an unidentified item: the selected one tries, as in the inventory. The message; empty: none.
	std::string identify(const ChestScreenLayout& layout, float x, float y, ChestState& chests, const ChestOpener& by);

  private:
	int chest_ = -1;
	InventoryGrid grid_;
	std::vector<Item> waiting_;
	std::optional<HeldItem> held_;
	float pressX_ = 0.f, pressY_ = 0.f, travelled_ = 0.f;

	void putBack(); // the held one, where it was
	// The grid as the chest has it: what was taken goes, what is new or waits gets the first free cell.
	void follow(const ChestLeft& left, const ChestOpener& by);
	ChestAct after(const ChestTaken& taken, const ChestState& chests, const ChestOpener& by);
};

#endif
