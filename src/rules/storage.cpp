#include "storage.h"

#include "character.h"
#include "chest_screen.h"
#include "item.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace {

constexpr float CELL = 4.8f;
constexpr float LEFT = 3.f, RIGHT = 157.f, BOTTOM = 32.f; // over the message line
constexpr float TITLE_H = 6.f, BUTTON_W = 23.f, BUTTON_H = 6.2f, GAP = 1.6f;

InventoryGrid& gridOf(Party& party, int member) {
	return member == FROM_STORAGE ? party.fort.storage : party.members[static_cast<size_t>(member)].inventory;
}

} // namespace

StorageLayout storageScreen() {
	constexpr float PIXEL = CELL / static_cast<float>(ITEM_CELL_PIXELS);
	constexpr float GRID_W = CELL * GRID_WIDTH, GRID_H = CELL * GRID_HEIGHT;
	StorageLayout l;
	l.cell = CELL;
	l.picture = {LEFT, BOTTOM, CHEST_PICTURE_W * PIXEL, CHEST_PICTURE_H * PIXEL};
	l.chest =
		{l.picture.x + CHEST_GRID_X * PIXEL, l.picture.y + l.picture.h - CHEST_GRID_Y * PIXEL - GRID_H, GRID_W, GRID_H};
	l.pack = {RIGHT - GRID_W, l.chest.y, GRID_W, GRID_H};
	l.title = {l.pack.x, l.pack.y + GRID_H + GAP, GRID_W, TITLE_H};
	l.exit = {RIGHT - BUTTON_W, l.pack.y - GAP - BUTTON_H, BUTTON_W, BUTTON_H};
	return l;
}

bool StorageDrag::press(const StorageLayout& layout, Party& party, int selected, float x, float y) {
	if (held_)
		return false;
	pack_ = std::max(selected, 0);
	const std::optional<std::pair<int, int>> inChest = gridCellAt(layout.chest, layout.cell, x, y);
	const std::optional<std::pair<int, int>> cell = inChest ? inChest : gridCellAt(layout.pack, layout.cell, x, y);
	if (!cell)
		return false;
	const int from = inChest ? FROM_STORAGE : pack_;
	const std::optional<PlacedItem> placed = gridOf(party, from).take(cell->first, cell->second);
	if (!placed)
		return false;
	held_ = heldFrom(*placed, from, cell->first, cell->second);
	pressX_ = x;
	pressY_ = y;
	travelled_ = 0.f;
	return true;
}

void StorageDrag::move(float x, float y) {
	if (held_)
		travelled_ = std::max(travelled_, std::hypot(x - pressX_, y - pressY_));
}

void StorageDrag::putBack(Party& party) {
	if (held_ && held_->cell)
		gridOf(party, held_->member).place(held_->item, held_->cell->first, held_->cell->second, held_->cells);
	held_.reset();
}

std::optional<StorageDrag::Cell> StorageDrag::over(const StorageLayout& layout, float x, float y) const {
	if (!held_)
		return std::nullopt;
	const std::optional<std::pair<int, int>> inChest = gridCellAt(layout.chest, layout.cell, x, y);
	const std::optional<std::pair<int, int>> cell = inChest ? inChest : gridCellAt(layout.pack, layout.cell, x, y);
	if (!cell)
		return std::nullopt;
	return Cell{inChest.has_value(), cell->first - held_->grabX, cell->second - held_->grabY};
}

StorageAct
StorageDrag::release(const StorageLayout& layout, const Tables& tables, Party& party, float x, float y, int portrait) {
	if (!held_)
		return {};
	const HeldItem held = *held_;
	move(x, y);
	const bool click = portrait < 0 && travelled_ <= CLICK_SLACK;
	const std::optional<Cell> cell = over(layout, x, y);
	int to = 0;
	std::optional<std::pair<int, int>> at;
	if (portrait >= 0) {
		to = portrait;
		at = gridOf(party, to).freeCell(held.cells);
	} else if (click) {
		to = held.member == FROM_STORAGE ? pack_ : FROM_STORAGE;
		at = gridOf(party, to).freeCell(held.cells);
	} else if (cell) {
		to = cell->chest ? FROM_STORAGE : pack_;
		at = std::pair{cell->x, cell->y};
	} else { // dropped beside both
		putBack(party);
		return {{}, {ActionEvent::Kind::PutDown}};
	}
	if (at && gridOf(party, to).place(held.item, at->first, at->second, held.cells)) {
		held_.reset();
		return {{}, {ActionEvent::Kind::PutDown}};
	}
	putBack(party);
	const std::string where = to == FROM_STORAGE ? std::string("the chest")
												 : party.members[static_cast<size_t>(to)].name + "'s pack";
	return {std::format("No room in {} for the {}", where, itemName(tables, held.item)), {ActionEvent::Kind::Refused}};
}
