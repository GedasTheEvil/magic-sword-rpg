#ifndef CHARACTER_SCREEN_H
#define CHARACTER_SCREEN_H

#include "../core/ui_layout.h"
#include "character.h"
#include "inventory.h"
#include "party_tables.h"
#include <array>
#include <optional>
#include <string>
#include <utility>

// The character's screen (plan inventory-screen, design.md Items), GL-free: the paper doll and the inventory grid on
// the 160 x 100 canvas (y up), where the pointer is on them, and the drag and drop of an item within the grid, onto the
// doll (equip's rule) and onto a portrait of the party bar (into that character's grid). src/game/character_view.h
// draws it; tests/unit/character_screen_test.cpp checks it.

struct CharacterScreenLayout {
	ui::Rect page; // the framed panel, above the party bar and its message line
	ui::Rect title; // the row of the character's name at its top
	ui::Rect doll; // the paper doll's area, left
	std::array<ui::Rect, DOLL_POSITIONS> wells; // a well per doll position (slotOf), where its item shows
	ui::Rect grid; // GRID_WIDTH x GRID_HEIGHT cells, right, row 0 at the top
	float cell = 0.f; // a grid cell's side
};

// The layout; the canvas is fixed (ui::visibleArea fits it to the window), so it is one for every window.
[[nodiscard]] CharacterScreenLayout characterScreen();
// The grid cell (x from the left, y from the top) under a canvas point; none off the grid.
[[nodiscard]] std::optional<std::pair<int, int>> gridCellAt(const CharacterScreenLayout& layout, float x, float y);
// The doll position whose well is under a canvas point; -1 for none.
[[nodiscard]] int wellAt(const CharacterScreenLayout& layout, float x, float y);
// The rect of an item of `cells` with its top left at grid cell (x, y).
[[nodiscard]] ui::Rect gridRect(const CharacterScreenLayout& layout, int x, int y, ItemCells cells);
// Where an item of `cells` shows in its well: its picture's shape fitted inside (no bigger than in the grid),
// centred, then moved by its row's doll offset (pixels of its picture, y down).
[[nodiscard]] ui::Rect
dollRect(const CharacterScreenLayout& layout, int position, ItemCells cells, int dollX, int dollY);

// --- Drag and drop ---

// An item the pointer holds, taken out of where it was (put back there when its drop is refused).
struct HeldItem {
	Item item;
	ItemCells cells;
	int grabX = 0, grabY = 0; // the cell of it the pointer took, from its top left
	int member = 0; // the character it came from...
	std::optional<std::pair<int, int>> cell; // ...its grid cell (top left)...
	int position = -1; // ...or its doll position
};

// Takes the item under (x, y) out of the character's grid or off its doll (a covered well gives the item covering
// it); none where there is none. An item off the doll is taken by its middle; its cells come from its picture under
// `mediaDir`.
[[nodiscard]] std::optional<HeldItem> pickUp(
	const Tables& tables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	float x,
	float y,
	const std::string& mediaDir
);

enum class DropOn : std::uint8_t { Nowhere, Grid, Doll, Portrait };
struct DropTarget {
	DropOn on = DropOn::Nowhere;
	int x = 0, y = 0; // Grid: the cell its top left goes to
	int position = -1; // Doll: the position it goes to
	int member = -1; // Portrait: the character
};

// The doll position an item dropped on the doll goes to: its slot's; a ring the ring well under the pointer
// (`well`), else the first free ring, else the first. -1 for an item that is not worn.
[[nodiscard]] int dollPositionFor(const Tables& tables, const Character& c, const ItemRow& item, int well);
// Where the held item lands with the pointer at (x, y): the portrait under it (`portrait`, -1 for none: the party
// bar's ui::portraitAt), else the grid (its top left where the pointer keeps the cell it took), else the doll, else
// nowhere.
[[nodiscard]] DropTarget dropTarget(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& shown,
	const HeldItem& held,
	float x,
	float y,
	int portrait
);
// Drops it for the character `shown`: into its grid, onto its doll (equip), into a portrait's character's grid at the
// first free cell. Refused (no room, the equip rule), or nowhere, it goes back where it came from. Returns the message
// line's text: why it was refused, or where it went to another character; empty for none.
std::string drop(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int shown,
	const HeldItem& held,
	const DropTarget& target
);
// Puts it back where it came from (its place is still free).
void putBack(Party& party, const HeldItem& held);

// Why an equip was refused (plan item-skill-ranks): "Gintaras has no Plate skill", "Knight's plate needs Plate at
// Expert: Darius is at Normal", "Darius's body is taken"; empty for Ok.
[[nodiscard]] std::string equipRefusal(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& item,
	int position,
	EquipCheck check
);
// An item's tooltip: its name, its numbers, its enchantment, the skill it needs and the rank (plan item-skill-ranks),
// its value. An unidentified one (plan unidentified-items): "Unknown ring", its plain numbers, that its magic is off
// and how to identify it, no value.
[[nodiscard]] std::string itemText(const Tables& tables, const PartyTables& partyTables, const Item& item);

// --- Identifying (plan unidentified-items) ---

// The item under (x, y) in the character's grid or on its doll; none where there is none.
[[nodiscard]] Item*
itemAt(Party& party, int member, const Tables& tables, const CharacterScreenLayout& layout, float x, float y);
// A right-click on an item: the character tries to identify it (identify, character.h). The message line's text
// (identifyText); empty where there is no item or it is known.
std::string identifyAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	float x,
	float y
);
// A slot's words: "main hand", "body".
[[nodiscard]] std::string slotText(Slot slot);

#endif
