#ifndef ITEM_GRID_VIEW_H
#define ITEM_GRID_VIEW_H

// The parts of a grid of items, drawn the same in the character's pack and in an open chest (plan chest-screen): the
// items at their cells, the cells one on the pointer would take, the one on the pointer. GL, between shapes, on the 160
// x 100 canvas; the grid's ground is the screen's own.

#include "item_icons.h"
#include "../render/font.h"
#include "../rules/character_screen.h"
#include "../rules/inventory.h"

struct ItemGridFrame {
	ui::Rect grid;
	float cell = 0.f;
	const HeldItem* held = nullptr; // on the pointer: nothing is pointed at
	bool pointer = false; // the pointer at x, y
	float x = 0.f, y = 0.f;
};

// An item at its cells, `row` its row: brighter under the pointer (`rim`: a light rim too, on a picture), its marks
// (broken, unidentified, coated).
void drawGridItem(
	const ItemGridFrame& frame,
	ItemIcons& icons,
	Font& small,
	const PlacedItem& placed,
	const ItemRow* row,
	bool rim
);
// The cells it would take: green where it fits, red where not.
void drawDropCells(const ui::Rect& r, bool fits);
// The item on the pointer, by the cell it was taken by; last, over everything.
void drawHeldItem(const ItemGridFrame& frame, ItemIcons& icons, const ItemRow& row);

#endif
