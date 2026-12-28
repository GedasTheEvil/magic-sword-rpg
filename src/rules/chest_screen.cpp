#include "chest_screen.h"
#include "character.h"
#include "hirelings.h"
#include "../world/item_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <utility>

namespace {

constexpr float CELL = 6.f;
constexpr float BOTTOM = 28.6f; // over the message line
constexpr float RIGHT = 157.f; // the content's right edge, the character's screen's
constexpr float SIDE_W = 23.f, BUTTON_H = 6.2f, HINT_H = 5.f, GAP = 1.6f;

} // namespace

ChestScreenLayout chestScreen() {
	constexpr float PIXEL = CELL / static_cast<float>(ITEM_CELL_PIXELS);
	ChestScreenLayout l;
	l.cell = CELL;
	const float w = CHEST_PICTURE_W * PIXEL, h = CHEST_PICTURE_H * PIXEL;
	l.picture = {(ui::CANVAS_W - w) / 2.f, BOTTOM, w, h};
	const float gridH = CELL * GRID_HEIGHT;
	l.grid =
		{l.picture.x + CHEST_GRID_X * PIXEL, l.picture.y + h - CHEST_GRID_Y * PIXEL - gridH, CELL * GRID_WIDTH, gridH};
	l.exit = {RIGHT - SIDE_W, BOTTOM + 2.f, SIDE_W, BUTTON_H};
	l.hint = {l.exit.x, l.exit.y + BUTTON_H + GAP, SIDE_W, HINT_H};
	return l;
}

const ItemRow& goldRow(int amount) {
	static const std::array<ItemRow, 3> ROWS = [] {
		std::array<ItemRow, 3> out;
		constexpr std::array<const char*, 3> PICTURES = {"gold_few", "gold_heap", "gold_hoard"};
		for (size_t i = 0; i < out.size(); i++) {
			out[i].id = out[i].picture = PICTURES[i]; // the id too: the pictures are kept by it
			out[i].name = "Gold";
		}
		return out;
	}();
	return ROWS[amount < GOLD_HEAP_FROM ? 0 : amount < GOLD_HOARD_FROM ? 1 : 2];
}

Item goldItem(int amount) { return Item{.id = GOLD_ITEM, .amount = amount}; }

const ItemRow* chestRow(const Tables& tables, const Item& item) {
	return isGold(item) ? &goldRow(item.amount) : tables.item(item.id);
}

ItemInfoBox goldInfo(const PartyTables& partyTables, const Party& party, int amount) {
	ItemInfoBox box{.name = std::format("{} gold", amount), .type = "Coins"};
	if (const int cut = hirelingsCut(partyTables, party, amount); cut > 0)
		box.lines.push_back(std::format("The hired help takes {} of it", cut));
	box.description = "It goes into the party's purse.";
	box.value = std::to_string(amount);
	return box;
}

ChestDrop chestDrop(
	const ChestScreenLayout& layout,
	const HeldItem& held,
	float x,
	float y,
	int portrait,
	float travelled,
	bool putIn
) {
	if (portrait >= 0)
		return {.on = ChestDropOn::Portrait, .member = portrait};
	const bool ours = held.member == FROM_CHEST;
	if (ours && travelled <= CLICK_SLACK)
		return {.on = ChestDropOn::Take};
	const std::optional<std::pair<int, int>> cell = gridCellAt(layout.grid, layout.cell, x, y);
	if (!cell || (!ours && !putIn))
		return {};
	return {.on = ChestDropOn::Grid, .x = cell->first - held.grabX, .y = cell->second - held.grabY};
}

void ChestInside::open(int chest, const ChestState& chests, const ChestOpener& by) {
	close();
	chest_ = chest;
	follow(chests.inside(static_cast<size_t>(chest)), by);
}

void ChestInside::follow(const ChestLeft& left, const ChestOpener& by) {
	std::vector<Item> things;
	if (left.gold > 0)
		things.push_back(goldItem(left.gold));
	for (const ChestItem& item : left.items)
		if (std::optional<Item> known = chestItem(by.tables, item))
			things.push_back(std::move(*known));
	InventoryGrid kept;
	for (const PlacedItem& p : grid_.items())
		if (const auto it = std::ranges::find(things, p.item); it != things.end()) {
			kept.place(p.item, p.x, p.y, p.cells);
			things.erase(it);
		}
	grid_ = std::move(kept);
	waiting_.clear();
	for (Item& thing : things) {
		const ItemCells cells = by.cells(*chestRow(by.tables, thing));
		if (const auto at = grid_.freeCell(cells))
			grid_.place(thing, at->first, at->second, cells);
		else
			waiting_.push_back(std::move(thing));
	}
}

bool ChestInside::press(const ChestScreenLayout& layout, float x, float y) {
	const std::optional<std::pair<int, int>> cell = gridCellAt(layout.grid, layout.cell, x, y);
	if (held_ || !cell)
		return false;
	const std::optional<PlacedItem> placed = grid_.take(cell->first, cell->second);
	if (!placed)
		return false;
	held_ = heldFrom(*placed, FROM_CHEST, cell->first, cell->second);
	pressX_ = x;
	pressY_ = y;
	travelled_ = 0.f;
	return true;
}

void ChestInside::move(float x, float y) {
	if (held_)
		travelled_ = std::max(travelled_, std::hypot(x - pressX_, y - pressY_));
}

void ChestInside::putBack() {
	if (held_ && held_->cell)
		grid_.place(held_->item, held_->cell->first, held_->cell->second, held_->cells);
	held_.reset();
}

ChestAct ChestInside::release(
	const ChestScreenLayout& layout,
	float x,
	float y,
	int portrait,
	ChestState& chests,
	const ChestOpener& by
) {
	if (!held_)
		return {};
	const HeldItem held = *held_;
	move(x, y);
	const ChestDrop to = chestDrop(layout, held, x, y, portrait, travelled_);
	if (to.on == ChestDropOn::Grid && grid_.place(held.item, to.x, to.y, held.cells)) {
		held_.reset();
		return {.event = {ActionEvent::Kind::PutDown}};
	}
	putBack();
	switch (to.on) {
	case ChestDropOn::Nowhere:
		return {.event = {ActionEvent::Kind::PutDown}};
	case ChestDropOn::Grid: {
		const std::string name = isGold(held.item) ? "gold" : itemName(by.tables, held.item);
		return {.text = "No room there for the " + name, .event = {ActionEvent::Kind::Refused}};
	}
	case ChestDropOn::Take:
	case ChestDropOn::Portrait:
		break;
	}
	const auto i = static_cast<size_t>(chest_);
	return after(isGold(held.item) ? chests.takeGold(i, by) : chests.take(i, held.item, by, to.member), chests, by);
}

ChestAct ChestInside::takeAll(ChestState& chests, const ChestOpener& by) {
	putBack();
	const auto i = static_cast<size_t>(chest_);
	ChestAct act = after(chests.takeAll(i, by), chests, by);
	act.close = chests.inside(i).empty();
	return act;
}

ChestAct ChestInside::after(const ChestTaken& taken, const ChestState& chests, const ChestOpener& by) {
	follow(chests.inside(static_cast<size_t>(chest_)), by);
	using Sounds = ActionEvent::Kind;
	const Sounds heard = taken.item ? Sounds::PutDown : taken.noRoom && !taken.gold ? Sounds::Refused : Sounds::None;
	return {.text = taken.text, .event = {heard}, .coins = taken.gold};
}

std::string
ChestInside::identify(const ChestScreenLayout& layout, float x, float y, ChestState& chests, const ChestOpener& by) {
	const std::optional<std::pair<int, int>> cell = gridCellAt(layout.grid, layout.cell, x, y);
	PlacedItem* placed = cell ? grid_.at(cell->first, cell->second) : nullptr;
	if (placed == nullptr || isGold(placed->item))
		return {};
	Character& who = by.party.members[static_cast<size_t>(std::max(by.selected, 0))];
	const Item before = placed->item;
	const IdentifyCheck check = ::identify(by.tables, who, placed->item);
	if (placed->item != before)
		chests.know(static_cast<size_t>(chest_), by.tables, before);
	return identifyText(by.tables, by.partyTables, who, placed->item, check);
}
