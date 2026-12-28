#ifndef CHARACTER_SCREEN_H
#define CHARACTER_SCREEN_H

#include "../core/rng.h"
#include "../core/ui_layout.h"
#include "action_event.h"
#include "character.h"
#include "character_stats.h"
#include "inventory.h"
#include "party_names.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "award_row.h"
#include <array>
#include <cstdint>
#include <functional>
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

// The buttons under the grid, MM7's: Stats (plan character-stats-page), Skills (plan character-skills-page),
// Inventory, Awards (plan awards-page) and Exit.
enum class ScreenButton : std::uint8_t { Stats, Skills, Inventory, Awards, Exit };
constexpr std::array<const char*, 5> SCREEN_BUTTON_NAMES = {"Stats", "Skills", "Inventory", "Awards", "Exit"};

// The page left of the paper doll: the inventory grid, the Stats page (plan character-stats-page), the Skills page
// (plan character-skills-page) or the Awards page (plan awards-page). The doll stays on each and still takes items on
// and off.
enum class CharacterPage : std::uint8_t { Inventory, Stats, Skills, Awards };
// The page a button shows; none for Exit.
[[nodiscard]] std::optional<CharacterPage> buttonPage(ScreenButton button);
// The button lit while a page is on.
[[nodiscard]] ScreenButton pageButton(CharacterPage page);

struct HeldItem;

struct CharacterScreenLayout {
	CharacterPage shown = CharacterPage::Inventory;
	ui::Rect page; // the content's bounds, above the message line, on the full screen's ground (ui::screenArea)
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
// A grid of GRID_WIDTH x GRID_HEIGHT cells, `cell` wide each, anywhere on the canvas (a pack's, a chest's: plan
// chest-screen): the cell under a point, an item's rect at a cell; the character's screen's own below.
[[nodiscard]] std::optional<std::pair<int, int>> gridCellAt(const ui::Rect& grid, float cell, float x, float y);
[[nodiscard]] ui::Rect gridRect(const ui::Rect& grid, float cell, int x, int y, ItemCells cells);
// The item `placed`, just taken out of a grid, on the pointer by its cell (x, y).
[[nodiscard]] HeldItem heldFrom(const PlacedItem& placed, int member, int x, int y);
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
	std::array<ui::Rect, STAT_ROWS> rows{}; // by StatRow, inside their panels; empty: not on the page
};
// `flat`: with the flat resistances (hasFlatResistance), three side by side on a line under the six, every line a
// little lower for it.
[[nodiscard]] StatsPageLayout statsPage(const CharacterScreenLayout& layout, bool flat = false);
// The row under a canvas point; none off them.
[[nodiscard]] std::optional<StatRow> statRowAt(const StatsPageLayout& page, float x, float y);

// The Skills page in the grid's place (plan character-skills-page, MM6's look): the header (name left, skill points
// right) and two panels side by side, Weapons then Magic left, Armour then Misc right; each group a heading, then the
// skills the character knows (level above 0) in skills.tsv's order, a row each. Lines shrink to fit when many are
// known.
constexpr std::array<const char*, 4> SKILL_GROUP_TITLES = {"Weapons", "Armour", "Magic", "Misc"}; // by SkillGroup
struct SkillHeading {
	SkillGroup group = SkillGroup::Weapon;
	ui::Rect rect;
};
struct SkillPageRow {
	Skill skill = Skill::None;
	ui::Rect rect;
};
struct SkillsPageLayout {
	ui::Rect header;
	std::array<ui::Rect, 2> panels{}; // left, right
	std::array<SkillHeading, SKILL_GROUP_NAMES.size()> headings{}; // in their panels' order: left top down, then right
	std::vector<SkillPageRow> rows; // the known skills, top down, left panel first
};
[[nodiscard]] SkillsPageLayout
skillsPage(const CharacterScreenLayout& layout, const PartyTables& tables, const Character& c);
// The skill of the row under a canvas point; none off them.
[[nodiscard]] std::optional<Skill> skillRowAt(const SkillsPageLayout& page, float x, float y);
// A left click on a skill's row: raises it (raiseSkill) and says nothing, or says why not ("Needs 5 skill points").
// A skill's level as the Skills page shows it: `4`, with the class's bonus `4 +5` (plan tier3-perks).
[[nodiscard]] std::string skillLevelText(const Character& c, Skill skill);
[[nodiscard]] std::string clickSkill(Character& c, Skill skill);
// The right-click info of a skill's row: its name, what it does, its level and rank, the next rank and the level it
// needs, the class's highest rank in it and the next level's cost.
// Its name and what it does, each rank's part ("Expert: ...") on a line of its own.
[[nodiscard]] std::string skillText(const SkillRow& row);
[[nodiscard]] std::string skillInfo(const PartyTables& tables, const Character& c, Skill skill);

// The Awards page in the grid's place (plan awards-page, MM's): the header (name and class) and one field panel of
// lines: first the quest log (plan village-quests: "Current quests", the quests given and not done, their log lines),
// then a heading per kind that has awards (Knowledge, Guilds, Promotions, Quests; awardsOf's order), then its rows;
// the party's path, once chosen, is the first row of Promotions on every member's page (plan path-choice).
// The bounties taken stand in the log (`bounties`: bountyLog), the collected ones' sum last under Quests, on every
// member's page (plan monthly-bounties).
// More lines than fit scroll: `scroll` lines down from the top, clamped to what there is.
constexpr std::array<const char*, 4> AWARD_KIND_TITLES =
	{"Knowledge", "Guilds", "Promotions", "Quests"}; // by AwardKind
constexpr const char* CURRENT_QUESTS_TITLE = "Current quests";
struct AwardLine {
	const AwardRow* award = nullptr; // none: the heading of `kind`, or a current quest's line
	AwardKind kind = AwardKind::Quest;
	ui::Rect rect;
	const QuestRow* quest = nullptr; // a current quest (plan village-quests)
	bool following = false; // the quest followers' line (plan hirelings; followersText)
	bool current = false; // in the quest log: its heading (no quest) or a quest's line
	std::string text; // what it says (an award's or a quest's), or its part of a text too long for one line
	bool more = false; // the text goes on from the line above (plan errand-gifts)
	Path path = Path::None; // the party's path, first under Promotions (plan path-choice; pathTitle)
	bool bounty = false; // a bounty to hunt (in the log), or the sum of the collected ones (plan monthly-bounties)
	// A row with a right-click text, not a heading nor the followers' or a bounty's line.
	[[nodiscard]] bool isRow() const { return award != nullptr || quest != nullptr || path != Path::None; }
};
// A text's parts no wider than a width (canvas units), a line each: the font's ui::wrap; none: never cut.
using AwardSplit = std::function<std::vector<std::string>(const std::string&, float)>;
constexpr float AWARD_INDENT = 2.f, AWARD_MORE_INDENT = 2.f; // a text under its heading; what goes on, further in
struct AwardsPageLayout {
	ui::Rect header;
	ui::Rect panel;
	std::vector<AwardLine> lines; // the ones shown, top down
	int scroll = 0; // clamped: 0 to maxScroll
	int maxScroll = 0; // 0: everything fits
	bool empty = true; // no awards and no current quests: the panel says "No awards yet"
};
[[nodiscard]] AwardsPageLayout awardsPage(
	const CharacterScreenLayout& layout,
	const PartyTables& tables,
	const Party& party,
	int member,
	int scroll = 0,
	const AwardSplit& split = {},
	const std::vector<std::string>& bounties = {}
);
// The award of the row under a canvas point; none off them (and on a heading, and on a current quest).
[[nodiscard]] const AwardRow* awardAt(const AwardsPageLayout& page, float x, float y);
// The line with a right-click text (an award, a current quest or the path) under a canvas point; none off them.
[[nodiscard]] const AwardLine* awardLineAt(const AwardsPageLayout& page, float x, float y);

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
	// Its grid cells (itemCellsOf: a foldable item's folded picture, plan foldable-items).
	[[nodiscard]] ItemCells cells(const ItemRow& item);
	// The whole cells its picture takes on the doll, never the folded one's (1 x 1 when it cannot be read).
	[[nodiscard]] ItemCells dollCells(const ItemRow& item);
	// Whether its picture on the doll covers pixel (x, y) from its top left: alpha at least half.
	[[nodiscard]] bool covers(const ItemRow& item, int x, int y);
	void set(const std::string& picture, AlphaMask mask) { masks_[picture] = std::move(mask); }

  private:
	std::string mediaDir_;
	std::map<std::string, AlphaMask> masks_;
	std::map<std::string, std::optional<ItemCells>> folded_; // a foldable picture's grid cells; none: not foldable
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

constexpr int FROM_CHEST = -1;
// An item the pointer holds, taken out of where it was (put back there when its drop is refused).
struct HeldItem {
	Item item;
	ItemCells cells;
	int grabX = 0, grabY = 0; // the cell of it the pointer took, from its top left
	int member = 0; // the character it came from (FROM_CHEST: an open chest, plan chest-screen)...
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

enum class DropOn : std::uint8_t { Nowhere, Grid, Doll, Portrait, Mix, Oil };
struct DropTarget {
	DropOn on = DropOn::Nowhere;
	int x = 0, y = 0; // Grid: the cell its top left goes to; Mix: the cell under the pointer (the item brewed into);
					  // Oil: a weapon's in the grid, when `position` is -1
	int position = -1; // Doll: the position it goes to; Oil: the worn weapon's
	int member = -1; // Portrait: the character
};

// The doll position an item dropped on the doll goes to: its slot's; a ring the first free ring, else the first; a
// second weapon the character may hold in the off hand (offHandFree) there while it is empty. -1 for an item that is
// not worn.
[[nodiscard]] int dollPositionFor(const Tables& tables, const Character& c, const ItemRow& item);
// Whether the weapon could go to the off hand now (plan weapon-armour-ranks): the main hand's leaves it, the rank
// allows it (offHandWeapon, weapon_ranks.h). dropTarget then takes the hand the pointer is nearer to.
[[nodiscard]] bool offHandFree(const Tables& tables, const Character& c, const ItemRow& item);
// Where the held item lands with the pointer at (x, y): the portrait under it (`portrait`, -1 for none: the party
// bar's ui::portraitAt), else the item under the pointer in the grid when the held one brews into it (Mix, mixable in
// alchemy.h; plan alchemy-base), or a held oil goes on it (Oil, oils in weapon_oils.h; plan weapon-oils; on the doll
// the worn weapon whose picture is under the pointer, found with `pictures`, null: none), else the grid (its top left
// where the pointer keeps the cell it took), else the doll's panel anywhere (its slot's position), else nowhere.
[[nodiscard]] DropTarget dropTarget(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& shown,
	const HeldItem& held,
	float x,
	float y,
	int portrait,
	ItemPictures* pictures = nullptr
);
// Drops it for the character `shown`: into its grid; onto an item there it brews into (plan alchemy-base: brew,
// alchemy.h; the result in that item's cell, or both lost in an explosion); an oil onto a weapon (plan weapon-oils:
// coatWeapon, used up); onto its doll (plan inventory-ux): a potion is drunk (drink, character.h, at game minute `now`;
// an expert alchemist keeps the empty bottle where the potion was), a worn item goes on (equip), swapping out what is
// in the way (swapOn); into a portrait's character's grid at the first free cell. Refused (no room, the equip rule), or
// nowhere, it goes back where it came from. Its text is the message line's: why it was refused, who drank or brewed
// it, or where it went to another character; empty for none. `pictures` gives the cells of the items a swap takes off;
// `rng` rolls an explosion. Its event is what the game lets hear (plan action-sounds): Refused with every why, PutDown
// also for a drop nowhere, None for an oiled weapon (no sound yet).
// A scroll on the doll (plan spell-scrolls): its spell is to be cast by `shown` who can (canCastScroll): it goes back
// where it was, `scroll` names its row and the game casts it (FightState::cast takes it).
struct Dropped {
	std::string text;
	ActionEvent event;
	const ItemRow* scroll = nullptr;
};
[[nodiscard]] Dropped drop(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int shown,
	const HeldItem& held,
	const DropTarget& target,
	ItemPictures& pictures,
	Rng& rng,
	double now
);
// Whether an item put on sounds of metal (plan action-sounds): a melee weapon but a staff, a ring or an amulet, a
// shield, a helmet, medium and heavy armour; the rest is cloth, leather or wood.
[[nodiscard]] bool wornAsMetal(const ItemRow& item);
// Puts `item` on at `position` in place of the worn items in the way (inTheWay, character.h; plan inventory-ux): they
// go into the character's grid, each at its first free cell. Only for an item canEquip refuses as SlotTaken (the skill,
// rank and slot rules pass). Returns empty when done; refused (no room for all of them): nothing changes, and the
// message ("No room in Darius's pack for the Leather armour").
std::string swapOn(const Tables& tables, Character& c, const Item& item, int position, ItemPictures& pictures);
// Puts it back where it came from (its place is still free).
void putBack(Party& party, const HeldItem& held);

// Why an equip was refused (plan item-skill-ranks): "Bruno has no Heavy armour skill", "Knight's plate needs Heavy
// armour at Expert: Darius is at Normal", "Darius's body is taken" (canEquip's callers; a drop swaps instead, plan
// inventory-ux); empty for Ok.
[[nodiscard]] std::string equipRefusal(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& item,
	int position,
	EquipCheck check
);
// An item's info box (plan item-info-box), in the parts its view places (game/item_info_view.h).
struct ItemInfoBox {
	std::string name; // the title: itemName ("Unknown ring" until identified)
	std::string type; // itemType: "Light armour"
	// A number each: "Damage: 3d3", "Special: Might +3", "Worn on: body", the skill it needs and the rank (plan
	// item-skill-ranks), a coat (plan weapon-oils), the spell it teaches one who reads it.
	std::vector<std::string> lines;
	std::vector<std::string>
		hints; // how to mend it (and the power that takes) or identify it (not: plan identify-no-hint)
	std::string description; // its row's; none until identified: it would tell what it is
	// A readable item's text (plan letters-runes), a paragraph each, only if `reader` can read it (canRead, reading.h);
	// else why not ("Eglė cannot read this: it needs Rune lore").
	std::vector<std::string> reading;
	std::string value; // gold, "0" for a quest item, "?" until identified
	std::string state; // in red: "Broken", "Not identified"; empty: neither
};
// The box of `item` for `reader` (none: as one who reads all), at game minute `now` (below 0: no time left on a coat).
// An unidentified one (plan unidentified-items) shows its plain numbers only. A rune item's signs are pictures: the
// view draws them, for anyone.
[[nodiscard]] ItemInfoBox itemInfoBox(
	const Tables& tables,
	const PartyTables& partyTables,
	const Item& item,
	const Character* reader = nullptr,
	double now = -1.0
);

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
// A right-click on a broken item (plan repair-skill): the party's best repairer tries to mend it (repairByParty,
// character.h). The message line's text; empty where there is no item or it is whole.
std::string repairAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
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
