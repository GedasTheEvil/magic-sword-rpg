#include "character_screen.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string_view>

namespace {

using ui::Rect;

constexpr Rect PAGE = {3.f, 28.f, 154.f, 70.f}; // above the party bar and its message line, as the spellbook's page
constexpr float PAD = 3.f; // the page's frame to its parts
constexpr float TITLE_H = 6.5f;
constexpr float CELL = 6.2f;
constexpr float RING = 6.f; // a ring's well, a side
constexpr float RING_STEP = 7.f;

// The wells on the doll, from its bottom left: a figure's shape (head over body, the hands either side, the feet
// under the belt), the ranged weapon at the left, the cloak at the right, the rings in a row along the bottom.
struct Well {
	Slot slot;
	Rect at;
};
constexpr std::array<Well, static_cast<size_t>(Slot::Ring)> WELLS = {{
	{Slot::MainHand, {11.f, 22.f, 9.f, 23.f}},
	{Slot::OffHand, {39.f, 22.f, 9.f, 23.f}},
	{Slot::Ranged, {1.f, 22.f, 9.f, 32.5f}},
	{Slot::Head, {24.5f, 46.5f, 10.f, 8.5f}},
	{Slot::Body, {21.5f, 22.f, 16.f, 23.f}},
	{Slot::Cloak, {49.5f, 22.f, 7.5f, 23.f}},
	{Slot::Belt, {21.5f, 15.5f, 16.f, 5.f}},
	{Slot::Hands, {39.f, 12.f, 9.f, 8.5f}},
	{Slot::Feet, {24.5f, 7.f, 10.f, 7.5f}},
	{Slot::Neck, {49.5f, 47.f, 7.5f, 7.5f}},
}};

// The positions a ring can go to.
constexpr int FIRST_RING = static_cast<int>(Slot::Ring);

} // namespace

CharacterScreenLayout characterScreen() {
	CharacterScreenLayout l;
	l.page = PAGE;
	l.title = {PAGE.x + PAD, PAGE.y + PAGE.h - PAD - TITLE_H, PAGE.w - 2 * PAD, TITLE_H};
	l.cell = CELL;
	const float gridW = CELL * GRID_WIDTH, gridH = CELL * GRID_HEIGHT;
	l.grid = {PAGE.x + PAGE.w - PAD - gridW, PAGE.y + PAD, gridW, gridH};
	l.doll = {PAGE.x + PAD, PAGE.y + PAD, l.grid.x - PAD - (PAGE.x + PAD), gridH};
	for (const Well& w : WELLS)
		l.wells[static_cast<size_t>(w.slot)] = {l.doll.x + w.at.x, l.doll.y + w.at.y, w.at.w, w.at.h};
	for (int r = 0; r < RING_SLOTS; r++) {
		const auto position = static_cast<size_t>(FIRST_RING) + static_cast<size_t>(r);
		l.wells[position] = {l.doll.x + 1.f + static_cast<float>(r) * RING_STEP, l.doll.y + 0.5f, RING, RING};
	}
	return l;
}

std::optional<std::pair<int, int>> gridCellAt(const CharacterScreenLayout& layout, float x, float y) {
	const Rect& g = layout.grid;
	if (!g.contains(x, y))
		return std::nullopt;
	const int cx = std::clamp(static_cast<int>(std::floor((x - g.x) / layout.cell)), 0, GRID_WIDTH - 1);
	const int cy = std::clamp(static_cast<int>(std::floor((g.y + g.h - y) / layout.cell)), 0, GRID_HEIGHT - 1);
	return std::pair{cx, cy};
}

int wellAt(const CharacterScreenLayout& layout, float x, float y) {
	for (int p = 0; p < DOLL_POSITIONS; p++)
		if (layout.wells[static_cast<size_t>(p)].contains(x, y))
			return p;
	return -1;
}

Rect gridRect(const CharacterScreenLayout& layout, int x, int y, ItemCells cells) {
	const Rect& g = layout.grid;
	const float w = static_cast<float>(cells.w) * layout.cell, h = static_cast<float>(cells.h) * layout.cell;
	return {g.x + static_cast<float>(x) * layout.cell, g.y + g.h - static_cast<float>(y) * layout.cell - h, w, h};
}

Rect dollRect(const CharacterScreenLayout& layout, int position, ItemCells cells, int dollX, int dollY) {
	const Rect well = layout.wells[static_cast<size_t>(position)].inset(0.4f);
	const auto cw = static_cast<float>(std::max(1, cells.w)), ch = static_cast<float>(std::max(1, cells.h));
	const float side = std::min({well.w / cw, well.h / ch, layout.cell}); // a cell's side
	const float w = cw * side, h = ch * side;
	const float unit = side / static_cast<float>(ITEM_CELL_PIXELS); // a picture pixel
	return {
		well.cx() - w / 2 + static_cast<float>(dollX) * unit,
		well.cy() - h / 2 - static_cast<float>(dollY) * unit,
		w,
		h
	};
}

// --- Drag and drop ---

std::optional<HeldItem> pickUp(
	const Tables& tables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	float x,
	float y,
	const std::string& mediaDir
) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y)) {
		std::optional<PlacedItem> placed = c.inventory.take(cell->first, cell->second);
		if (!placed)
			return std::nullopt;
		return HeldItem{
			placed->item,
			placed->cells,
			cell->first - placed->x,
			cell->second - placed->y,
			member,
			std::pair{placed->x, placed->y},
			-1
		};
	}
	const int well = wellAt(layout, x, y);
	const int position = coveredBy(tables, c, well);
	if (position < 0)
		return std::nullopt;
	Item item = unequip(tables, c, position);
	const ItemRow* row = tables.item(item.id);
	const ItemCells cells = row != nullptr ? itemCellsOf(*row, mediaDir) : ItemCells{};
	return HeldItem{std::move(item), cells, cells.w / 2, cells.h / 2, member, std::nullopt, position};
}

int dollPositionFor(const Tables& tables, const Character& c, const ItemRow& item, int well) {
	if (!item.slot)
		return -1;
	if (*item.slot != Slot::Ring)
		return static_cast<int>(*item.slot);
	if (well >= FIRST_RING && well < DOLL_POSITIONS)
		return well;
	for (int p = FIRST_RING; p < DOLL_POSITIONS; p++)
		if (coveredBy(tables, c, p) < 0)
			return p;
	return FIRST_RING;
}

DropTarget dropTarget(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& shown,
	const HeldItem& held,
	float x,
	float y,
	int portrait
) {
	if (portrait >= 0)
		return {.on = DropOn::Portrait, .member = portrait};
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y))
		return {.on = DropOn::Grid, .x = cell->first - held.grabX, .y = cell->second - held.grabY};
	if (layout.doll.contains(x, y)) {
		const ItemRow* item = tables.item(held.item.id);
		const int position = item != nullptr ? dollPositionFor(tables, shown, *item, wellAt(layout, x, y)) : -1;
		return {.on = DropOn::Doll, .position = position};
	}
	return {};
}

void putBack(Party& party, const HeldItem& held) {
	Character& c = party.members[static_cast<size_t>(held.member)];
	if (held.cell)
		c.inventory.place(held.item, held.cell->first, held.cell->second, held.cells);
	else if (held.position >= 0 && held.position < DOLL_POSITIONS)
		c.doll[static_cast<size_t>(held.position)] = held.item;
}

std::string drop(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int shown,
	const HeldItem& held,
	const DropTarget& target
) {
	const ItemRow* item = tables.item(held.item.id);
	const std::string name = itemName(tables, held.item);
	std::string refused;
	switch (target.on) {
	case DropOn::Nowhere:
		break;
	case DropOn::Grid:
		if (party.members[static_cast<size_t>(shown)].inventory.place(held.item, target.x, target.y, held.cells))
			return {};
		refused = "No room there for the " + name;
		break;
	case DropOn::Doll: {
		Character& c = party.members[static_cast<size_t>(shown)];
		if (item == nullptr)
			break;
		const EquipCheck check = equip(tables, c, held.item, target.position);
		if (check == EquipCheck::Ok)
			return {};
		refused = equipRefusal(tables, partyTables, c, held.item, target.position, check);
		break;
	}
	case DropOn::Portrait: {
		Character& to = party.members[static_cast<size_t>(target.member)];
		const std::optional<std::pair<int, int>> at = to.inventory.freeCell(held.cells);
		if (at && to.inventory.place(held.item, at->first, at->second, held.cells))
			return target.member == held.member ? std::string{} : std::format("{} to {}", name, to.name);
		refused = std::format("No room in {}'s pack for the {}", to.name, name);
		break;
	}
	}
	putBack(party, held);
	return refused;
}

// --- Texts ---

std::string slotText(Slot slot) {
	std::string text = SLOT_NAMES[static_cast<size_t>(slot)];
	std::ranges::replace(text, '_', ' ');
	return text;
}

std::string equipRefusal(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& held,
	int position,
	EquipCheck check
) {
	const ItemRow* row = tables.item(held.id);
	if (row == nullptr || check == EquipCheck::Ok)
		return {};
	const ItemRow& item = *row;
	const std::string name = itemName(tables, held); // "Unknown ring" until identified
	const auto rankName = [&](Rank r) { return partyTables.rankName[static_cast<size_t>(r)]; };
	switch (check) {
	case EquipCheck::Ok:
		return {};
	case EquipCheck::NotWorn:
		return std::format("{} cannot be worn", name);
	case EquipCheck::WrongSlot:
		return std::format("The {} goes on the {}", name, item.slot ? slotText(*item.slot) : "doll");
	case EquipCheck::SkillMissing:
		return std::format("{} has no {} skill", c.name, partyTables.skill(item.skill).name);
	case EquipCheck::RankTooLow:
		return std::format(
			"The {} needs {} at {}: {} is at {}",
			name,
			partyTables.skill(item.skill).name,
			rankName(item.rank),
			c.name,
			rankName(c.skill(item.skill).rank)
		);
	case EquipCheck::SlotTaken: {
		// The slot whose item is in the way: the one dropped on, else the first one it also covers.
		Slot taken = slotOf(position);
		if (coveredBy(tables, c, position) < 0)
			for (Slot s : item.covers)
				if (s != Slot::Ring && coveredBy(tables, c, static_cast<int>(s)) >= 0) {
					taken = s;
					break;
				}
		return std::format("{}'s {} is taken", c.name, slotText(taken));
	}
	}
	return {};
}

std::string itemText(const Tables& tables, const PartyTables& partyTables, const Item& held) {
	const ItemRow* row = tables.item(held.id);
	if (row == nullptr)
		return held.id;
	const ItemRow& item = *row;
	std::string text = itemName(tables, held);
	if (item.damage.count > 0) {
		text += "\nDamage " + diceText(item.damage);
		if (item.attack != 0)
			text += std::format(", attack {:+}", item.attack);
		if (item.twoHanded)
			text += ", two-handed";
	}
	if (item.armour > 0)
		text += std::format("\nArmour {}", item.armour);
	if (const EnchantmentRow* e = activeEnchantment(tables, held))
		text += "\n" + enchantmentText(*e, held.amount);
	if (item.slot)
		text += "\nWorn on the " + slotText(*item.slot);
	if (item.skill != Skill::None) {
		text += "\nNeeds the " + partyTables.skill(item.skill).name + " skill";
		if (item.rank != Rank::Normal)
			text += " at " + partyTables.rankName[static_cast<size_t>(item.rank)];
	}
	if (!held.identified)
		text += std::format(
			"\nNot identified: its magic does not work\nRight-click to identify ({} {})",
			partyTables.skill(Skill::IdentifyItem).name,
			identifyDifficulty(tables, held)
		);
	else if (const int value = itemValue(tables, held); value > 0)
		text += std::format("\nValue {} gold", value);
	return text;
}

// --- Identifying ---

Item* itemAt(Party& party, int member, const Tables& tables, const CharacterScreenLayout& layout, float x, float y) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y)) {
		PlacedItem* placed = c.inventory.at(cell->first, cell->second);
		return placed != nullptr ? &placed->item : nullptr;
	}
	const int position = coveredBy(tables, c, wellAt(layout, x, y));
	return position >= 0 ? &c.doll[static_cast<size_t>(position)] : nullptr;
}

std::string identifyAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	float x,
	float y
) {
	Item* item = itemAt(party, member, tables, layout, x, y);
	if (item == nullptr)
		return {};
	Character& c = party.members[static_cast<size_t>(member)];
	const IdentifyCheck check = identify(tables, c, *item);
	return identifyText(tables, partyTables, c, *item, check);
}
