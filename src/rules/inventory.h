#ifndef INVENTORY_H
#define INVENTORY_H

#include "item.h"
#include "../world/tables_fwd.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

// A character's inventory grid (plan party-stats, design.md Party): MM's grid of 64-pixel cells, each item at a cell
// taking its picture's cells (itemCells), none overlapping. No weight: the grid is the limit.

constexpr int GRID_WIDTH = 14, GRID_HEIGHT = 9; // MM7's

// An item's cells in the grid (wide, tall).
struct ItemCells {
	int w = 1, h = 1;
};

// The cells of an item's grid picture (itemGridPictureFile: a foldable item's folded one, plan foldable-items); 1 x 1
// when it cannot be read (bin/tablecheck reports a missing one).
[[nodiscard]] ItemCells itemCellsOf(const ItemRow& item, const std::string& mediaDir);

struct PlacedItem {
	Item item;
	int x = 0, y = 0; // the top left cell
	ItemCells cells;
};

class InventoryGrid {
  public:
	// Whether an item of `cells` fits with its top left at (x, y): inside the grid, over no other item.
	[[nodiscard]] bool fits(int x, int y, ItemCells cells) const;
	// Puts it there if it fits.
	bool place(const Item& item, int x, int y, ItemCells cells);
	// The first cell it fits at, row by row from the top left (MM's auto-placing of a picked up item).
	[[nodiscard]] std::optional<std::pair<int, int>> freeCell(ItemCells cells) const;
	// Takes out the item that covers (x, y).
	std::optional<PlacedItem> take(int x, int y);
	[[nodiscard]] const PlacedItem* at(int x, int y) const;
	[[nodiscard]] PlacedItem* at(int x, int y);
	[[nodiscard]] const std::vector<PlacedItem>& items() const { return placed; }

  private:
	std::vector<PlacedItem> placed;
};

// Moves the item covering (x, y) in `from` to `to`: at (toX, toY), or its first free cell when none is given. False,
// and nothing moved, when there is no item there or it does not fit. `from` and `to` may be the same grid.
bool moveItem(
	InventoryGrid& from,
	int x,
	int y,
	InventoryGrid& to,
	std::optional<std::pair<int, int>> target = std::nullopt
);

#endif
