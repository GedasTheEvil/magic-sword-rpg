#ifndef CHARACTER_SCREEN_H
#define CHARACTER_SCREEN_H

#include "../core/ui_layout.h"
#include "character.h"
#include "character_stats.h"
#include "inventory.h"
#include "party_tables.h"
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The character's screen (plan inventory-screen, design.md Items), GL-free: MM7's layout on the 160 x 100 canvas (y
// up): the inventory grid left, the buttons under it, the paper doll's panel right; where the pointer is on them, the
// paper doll's layers (MM6's: the items drawn on the figure, picked by the pixel under the pointer) and the drag and
// drop of an item within the grid, onto the doll (equip's rule) and onto a portrait of the party bar (into that
// character's grid). src/game/character_view.h draws it; tests/unit/character_screen_test.cpp checks it.

// The paper doll's picture in pixels (tools/paper_doll.py renders every layer at this size, one camera): the room,
// the figure, its fist, and the item pictures placed on it by their rows' doll_offset. A pixel is the grid's: a cell
// ITEM_CELL_PIXELS of them, so an item is as large on the doll as in the grid.
constexpr int DOLL_PICTURE_W = 608, DOLL_PICTURE_H = 656;

// The buttons under the grid, MM7's: Stats (plan character-stats-page), Inventory and Exit work; Skills is plan
// character-skills-page's.
enum class ScreenButton : std::uint8_t { Stats, Skills, Inventory, Exit };
constexpr std::array<const char*, 4> SCREEN_BUTTON_NAMES = {"Stats", "Skills", "Inventory", "Exit"};

// The page left of the paper doll: the inventory grid or the Stats page (plan character-stats-page). The doll stays on
// both and still takes items on and off.
enum class CharacterPage : std::uint8_t { Inventory, Stats };

struct CharacterScreenLayout {
	CharacterPage shown = CharacterPage::Inventory;
	ui::Rect page; // the framed panel, above the party bar and its message line
	ui::Rect grid; // GRID_WIDTH x GRID_HEIGHT cells, left, row 0 at the top; the Stats page in its place
	float cell = 0.f; // a grid cell's side
	std::array<ui::Rect, SCREEN_BUTTON_NAMES.size()> buttons{}; // under the grid
	ui::Rect doll; // the paper doll's panel, right: its picture's frame
	ui::Rect title; // the character's name, a label at the doll panel's top
	// Canvas units a picture pixel.
	[[nodiscard]] float pixel() const { return cell / static_cast<float>(ITEM_CELL_PIXELS); }
};

// The layout; the canvas is fixed (ui::visibleArea fits it to the window), so it is one for every window.
[[nodiscard]] CharacterScreenLayout characterScreen(CharacterPage shown = CharacterPage::Inventory);
// The grid cell (x from the left, y from the top) under a canvas point; none off the grid or on the Stats page.
[[nodiscard]] std::optional<std::pair<int, int>> gridCellAt(const CharacterScreenLayout& layout, float x, float y);
// The rect of an item of `cells` with its top left at grid cell (x, y).
[[nodiscard]] ui::Rect gridRect(const CharacterScreenLayout& layout, int x, int y, ItemCells cells);
// The button under a canvas point; none off them.
[[nodiscard]] std::optional<ScreenButton> buttonAt(const CharacterScreenLayout& layout, float x, float y);

// The Stats page in the grid's place (plan character-stats-page, MM8's look without luck): the header (name and class
// left, skill points right) and two columns of three panels, a row each for StatRow (character_stats.h).
constexpr int STAT_PANELS = 6;
struct StatsPageLayout {
	ui::Rect header;
	std::array<ui::Rect, STAT_PANELS> panels{}; // left column top down, then the right one
	std::array<ui::Rect, STAT_ROWS> rows{}; // by StatRow, inside their panels
};
[[nodiscard]] StatsPageLayout statsPage(const CharacterScreenLayout& layout);
// The row under a canvas point; none off them.
[[nodiscard]] std::optional<StatRow> statRowAt(const StatsPageLayout& page, float x, float y);

// --- The item pictures ---

// An item picture's alpha (0 see-through .. 255), row 0 its top.
struct AlphaMask {
	int width = 0, height = 0;
	std::vector<std::uint8_t> alpha;
};

// The item pictures' cells and shapes (media/textures/inventory/<picture>.png under the media directory), read at
// their first use; GL-free, so the doll's hit test is a rule. Tests set their own shapes (`set`).
class ItemPictures {
  public:
	explicit ItemPictures(std::string mediaDir) : mediaDir_(std::move(mediaDir)) {}
	// Its grid cells, from its picture's size (1 x 1 when it cannot be read).
	[[nodiscard]] ItemCells cells(const ItemRow& item);
	// Whether its picture covers pixel (x, y) from its top left: alpha at least half.
	[[nodiscard]] bool covers(const ItemRow& item, int x, int y);
	void set(const std::string& picture, AlphaMask mask) { masks_[picture] = std::move(mask); }

  private:
	std::string mediaDir_;
	std::map<std::string, AlphaMask> masks_;
	const AlphaMask& mask(const ItemRow& item);
};

// --- The paper doll ---

// A layer of the doll, in its draw order: the figure (portrait's), an item (doll position), the figure's fist over
// the main-hand weapon.
enum class DollPart : std::uint8_t { Figure, Item, Fist };
struct DollLayer {
	DollPart part = DollPart::Item;
	int position = -1; // Item: its doll position
	int x = 0, y = 0, w = DOLL_PICTURE_W, h = DOLL_PICTURE_H; // on the doll's picture, pixels, y down
	ui::Rect rect{}; // on the canvas
};
// The doll positions in their draw order, back to front: the cloak and the ranged weapon (on the back) behind the
// figure, then body armour, boots, gloves, belt, amulet, helm, shield and the main-hand weapon (the fist over it), the
// rings in a column at the panel's right edge (too small to show on the body, MM's way).
[[nodiscard]] std::vector<DollLayer>
dollLayers(const CharacterScreenLayout& layout, const Tables& tables, const Character& c, ItemPictures& pictures);
// Where an item that has no doll_offset goes on the doll's picture: its picture centred on its slot's place
// (pixels, y down); the rings stacked by their position.
[[nodiscard]] std::pair<int, int> dollAnchor(int position);
// The doll position whose item is topmost under a canvas point, by its picture's pixel there; -1 for none.
[[nodiscard]] int dollItemAt(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& c,
	ItemPictures& pictures,
	float x,
	float y
);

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

// Takes the item under (x, y) out of the character's grid or off its doll (the topmost picture under it, dollItemAt);
// none where there is none. The pointer keeps the cell of it it took.
[[nodiscard]] std::optional<HeldItem> pickUp(
	const Tables& tables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
);

enum class DropOn : std::uint8_t { Nowhere, Grid, Doll, Portrait };
struct DropTarget {
	DropOn on = DropOn::Nowhere;
	int x = 0, y = 0; // Grid: the cell its top left goes to
	int position = -1; // Doll: the position it goes to
	int member = -1; // Portrait: the character
};

// The doll position an item dropped on the doll goes to: its slot's; a ring the first free ring, else the first. -1
// for an item that is not worn.
[[nodiscard]] int dollPositionFor(const Tables& tables, const Character& c, const ItemRow& item);
// Where the held item lands with the pointer at (x, y): the portrait under it (`portrait`, -1 for none: the party
// bar's ui::portraitAt), else the grid (its top left where the pointer keeps the cell it took), else the doll's panel
// anywhere (its slot's position), else nowhere.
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
// An item's info box: its name, its numbers, its enchantment, the skill it needs and the rank (plan item-skill-ranks),
// its value. An unidentified one (plan unidentified-items): "Unknown ring", its plain numbers, that its magic is off
// and how to identify it, no value.
[[nodiscard]] std::string itemText(const Tables& tables, const PartyTables& partyTables, const Item& item);

// --- Identifying (plan unidentified-items) ---

// The item under (x, y) in the character's grid or on its doll; none where there is none.
[[nodiscard]] Item* itemAt(
	Party& party,
	int member,
	const Tables& tables,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
);
// A right-click on an item: the character tries to identify it (identify, character.h). The message line's text
// (identifyText); empty where there is no item or it is known.
std::string identifyAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
);
// A slot's words: "main hand", "body".
[[nodiscard]] std::string slotText(Slot slot);

#endif
