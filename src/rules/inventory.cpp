#include "inventory.h"

#include "../world/png_grid.h"
#include "../core/paths.h"
#include <algorithm>
#include <utility>

ItemCells itemCellsOf(const ItemRow& item, const std::string& mediaDir) {
	int width = 0, height = 0;
	if (!readPngSize(Paths::find(mediaDir + "textures/inventory", item.picture + ".png"), width, height))
		return {};
	return {std::max(1, itemCells(width)), std::max(1, itemCells(height))};
}

namespace {

bool overlaps(const PlacedItem& p, int x, int y, ItemCells cells) {
	return x < p.x + p.cells.w && p.x < x + cells.w && y < p.y + p.cells.h && p.y < y + cells.h;
}

} // namespace

bool InventoryGrid::fits(int x, int y, ItemCells cells) const {
	if (x < 0 || y < 0 || cells.w < 1 || cells.h < 1 || x + cells.w > GRID_WIDTH || y + cells.h > GRID_HEIGHT)
		return false;
	return std::ranges::none_of(placed, [&](const PlacedItem& p) { return overlaps(p, x, y, cells); });
}

bool InventoryGrid::place(const Item& item, int x, int y, ItemCells cells) {
	if (!fits(x, y, cells))
		return false;
	placed.push_back({item, x, y, cells});
	return true;
}

std::optional<std::pair<int, int>> InventoryGrid::freeCell(ItemCells cells) const {
	for (int y = 0; y < GRID_HEIGHT; y++)
		for (int x = 0; x < GRID_WIDTH; x++)
			if (fits(x, y, cells))
				return std::pair{x, y};
	return std::nullopt;
}

const PlacedItem* InventoryGrid::at(int x, int y) const {
	const auto it = std::ranges::find_if(placed, [&](const PlacedItem& p) { return overlaps(p, x, y, {}); });
	return it == placed.end() ? nullptr : &*it;
}

PlacedItem* InventoryGrid::at(int x, int y) {
	const auto it = std::ranges::find_if(placed, [&](const PlacedItem& p) { return overlaps(p, x, y, {}); });
	return it == placed.end() ? nullptr : &*it;
}

std::optional<PlacedItem> InventoryGrid::take(int x, int y) {
	const auto it = std::ranges::find_if(placed, [&](const PlacedItem& p) { return overlaps(p, x, y, {}); });
	if (it == placed.end())
		return std::nullopt;
	PlacedItem item = std::move(*it);
	placed.erase(it);
	return item;
}

bool moveItem(InventoryGrid& from, int x, int y, InventoryGrid& to, std::optional<std::pair<int, int>> target) {
	std::optional<PlacedItem> item = from.take(x, y);
	if (!item)
		return false;
	if (!target)
		target = to.freeCell(item->cells);
	if (target && to.place(item->item, target->first, target->second, item->cells))
		return true;
	from.place(item->item, item->x, item->y, item->cells); // back where it was: its cells are still free
	return false;
}
