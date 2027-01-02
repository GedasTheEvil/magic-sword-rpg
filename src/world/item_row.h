#ifndef ITEM_ROW_H
#define ITEM_ROW_H

#include "rule_names.h"
#include "tsv.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The rows of the items, the enchantments, the mixes and the rune signs (plan data-tables; tables.h loads them).

constexpr int MAX_TREASURE_LEVEL = 6; // MM's treasure levels: the range an enchantment rolls at

// What a readable item is written in (plan letters-runes, game-lore.md Tongues and letters): none (anyone reads it),
// letters (the reader needs the letters knowledge and the item's tongue) or rune signs (rune lore). A rune stone is
// in runes whatever its row says.
enum class Script : std::uint8_t { None, Letters, Runes };
constexpr std::array<const char*, 3> SCRIPT_NAMES = {"none", "letters", "runes"};

// One sign of a rune item's line (plan letters-runes): a rune_signs.tsv id; big: the dominant one, drawn larger (a
// rune stone's school sign).
struct RuneMark {
	std::string id;
	bool big = false;
	bool operator==(const RuneMark&) const = default;
};

// An inventory picture's grid cells come from its pixel size: ITEM_CELL_PIXELS a cell, rounded up.
constexpr int ITEM_CELL_PIXELS = 64;
constexpr int MAX_ITEM_CELLS = 9; // a side: the grid's height (the spear, plan inventory-screen)
[[nodiscard]] constexpr int itemCells(int pixels) { return (pixels + ITEM_CELL_PIXELS - 1) / ITEM_CELL_PIXELS; }

// What drinking a potion does (plan inventory-ux): the potions table's `effect`, by its `amount` (plan alchemy-base:
// mana, poison; plan alchemy-elements: resist, the resistance of its `resist` column (and `resist2`), timed as might
// is; plan alchemy-master: attack, damage and armour, timed too; harden: no drink, dropped on a weapon, armour or jewel
// it hardens it, weapon_oils.h; plan alchemy-grey: regen and regen_mana, health or mana back every ten minutes).
enum class PotionEffect : std::uint8_t {
	None,
	Heal,
	CurePoison,
	Might,
	Mana,
	Poison,
	Resist,
	Attack,
	Damage,
	Armour,
	Harden,
	Regen,
	RegenMana
};
constexpr std::array<const char*, 13> POTION_EFFECT_NAMES = {
	"none",
	"heal",
	"cure_poison",
	"might",
	"mana",
	"poison",
	"resist",
	"attack",
	"damage",
	"armour",
	"harden",
	"regen",
	"regen_mana"
};

// What using an item on a character's figure does (plan map-items): misc.tsv's `use`, `food N` (days into the party's
// store) or `skill_points N` (the user's own); useItem, rules/character.h.
enum class ItemUse : std::uint8_t { None, Food, SkillPoints };
constexpr std::array<const char*, 3> ITEM_USE_NAMES = {"none", "food", "skill_points"};

struct ItemRow {
	std::string id, name;
	ItemKind kind = ItemKind::Misc;
	// media/textures/inventory/<picture>.png, in the grid (a foldable item's: itemGridPictureFile) and on the doll;
	// default: the id
	std::string picture;
	std::string model; // media/models/items/<model>.md3 (lying in the world); empty: none yet
	std::string texture; // media/textures/items/<texture>.png; default: the model's
	int value = 0; // gold
	// The Identify item power it needs (plan unidentified-items): 0 known when found; above 0 found unidentified
	// (potions). An enchanted item is found unidentified whatever this says (src/rules/item.h).
	int identify = 0;
	// Its treasure level (plan monster-loot), 0: never found; none: by its value (treasureLevel, rules/loot.h).
	std::optional<int> treasure;
	// The info box's (plan item-info-box): its Type where the derived one is wrong (itemType, rules/item.h; empty:
	// derived) and its text, one to three sentences (every shipped item has one: tables_test.cpp).
	std::string type, description;
	// Worn and wielded items (melee, ranged, armour, jewellery).
	std::optional<Slot> slot;
	std::vector<Slot> covers; // every slot it takes, its own first; nothing else goes in them
	// Its picture's top left on the paper doll's picture, in its pixels (y down), as tools/paper_doll.py rendered it
	// on the doll's body (plan inventory-screen); not dollPlaced (no doll_offset): centred on its slot's anchor.
	int dollX = 0, dollY = 0;
	bool dollPlaced = false;
	Skill skill = Skill::None;
	Rank rank = Rank::Normal; // the skill's rank it needs (plan item-skill-ranks); normal: any rank
	Dice damage; // weapons
	int attack = 0; // the to-hit bonus, weapons
	float recovery = 2.f; // seconds a character waits after a blow or a shot with it (plan monster-combat), weapons
	bool twoHanded = false; // melee
	int armour = 0; // the armour value, armour
	std::string text; // books and quest items: the text id (letters, notes, books), read by a right-click
	std::string teaches; // books and rune stones: the spell (spells.tsv) it teaches (plan magic-normal-spells)
	// Scrolls and rune sticks (plan spell-scrolls): the spell (spells.tsv) it casts once, and the skill it casts it at.
	std::string casts;
	int castLevel = 0;
	Rank castRank = Rank::Normal;
	// Books, rune stones and scrolls (plan letters-runes): its script, a letters item's tongue (a knowledge row: latin,
	// germanic) and a runes item's line of signs.
	Script script = Script::None;
	std::string tongue;
	std::vector<RuneMark> signs;
	PotionEffect potion = PotionEffect::None; // potions: what drinking it does...
	int potionAmount = 0; // ...by how much (heal: health; mana: mana; might, resist: points)...
	DamageType resist = DamageType::Physical; // ...a resist's: the damage type it is against (plan alchemy-elements)
	std::optional<DamageType> resistToo; // ...and a second one, by as much (plan alchemy-master)...
	int perPower = 0; // ...+1 per this much of the potion's power (plan alchemy-base); 0: flat
	// The power of one bought or found (a brewed one: Item::power); a reagent's: added to the brewer's (plan
	// alchemy-elements).
	int power = 0;
	// An oil (plan weapon-oils): coatDamage above 0, it coats a weapon with extra damage of the type `coat`, + 1 per
	// coatPerPower of its power (0: flat).
	DamageType coat = DamageType::Poison;
	int coatDamage = 0, coatPerPower = 0;
	bool coatDrain = false; // plan alchemy-elements: no damage on the hit, a drain of so much health a tick after it
	std::string says; // what the drinker notices, after the drink's line ("it tastes of nothing"); empty: nothing
	std::string plant; // reagents (plan foraging): the decor row a `forage` line draws where it grows; empty: none
	// A quest or a misc item (plan promotion-quests): the decor row an `item` line of a map draws; empty: none.
	std::string lies;
	ItemUse use = ItemUse::None; // a misc item's, by useAmount (plan map-items)
	int useAmount = 0;
	int line = 0;
};

// An item's picture, media/textures/inventory/<picture>.png under `mediaDir`: on the doll and in the info box.
[[nodiscard]] std::string itemPictureFile(const ItemRow& item, const std::string& mediaDir);
// Its picture in a grid and while dragged (plan foldable-items): <picture>_folded.png for a foldable item (one that
// has that file: the cloak), else its picture.
[[nodiscard]] std::string itemGridPictureFile(const ItemRow& item, const std::string& mediaDir);

// The file of a kind, relative to the tables' directory: `items/melee.tsv`.
std::string itemFile(ItemKind kind);

// --- Enchantments ---

// The items an enchantment goes on: weapons (melee and ranged), worn items (armour and jewellery) or both.
enum class Applies : std::uint8_t { Weapon, Worn, Any };
constexpr std::array<const char*, 3> APPLIES_NAMES = {"weapon", "worn", "any"};

[[nodiscard]] bool weaponOnly(Effect effect);

struct EnchantmentRow {
	std::string id, name; // name: the suffix ("of Fire")
	Applies applies = Applies::Any;
	Effect effect = Effect::Might;
	Dice amount; // a number or dice
	int levelMin = 1, levelMax = MAX_TREASURE_LEVEL;
	float priceFactor = 1.f; // the item's value times this
	int line = 0;
};

// --- Alchemy (plan alchemy-base, design.md Alchemy) ---

// A mix: two inputs (item ids, either order) make the result (a potion), the brewer's Alchemy at the rank or above;
// no rank (`none`): anyone, no skill (a reagent in an empty bottle).
struct AlchemyRow {
	std::string input1, input2, result;
	std::optional<Rank> rank;
	int line = 0;
};

// --- Rune signs (plan letters-runes, game-lore.md Runes) ---

// Where a sign comes from: a picture of nature or daily life (at least four in five), or a letter borrowed from the
// neighbours (Latin, Slavic, Norse, a rare odd one).
enum class RuneOrigin : std::uint8_t { Nature, Borrowed };
constexpr std::array<const char*, 2> RUNE_ORIGIN_NAMES = {"nature", "borrowed"};
// A rune sign: its picture is RUNE_SIGNS_FOLDER/<id>.png, RUNE_SIGN_PIXELS a side (plan baltic-folk-signs: one file
// a sign); meaning: what it stands for, read with rune lore.
struct RuneSignRow {
	std::string id, meaning;
	RuneOrigin origin = RuneOrigin::Nature;
	int line = 0;
};
inline constexpr const char* RUNE_SIGNS_FOLDER = "textures/runes/signs"; // under MEDIA_DIR
constexpr int RUNE_SIGN_PIXELS = 64; // a sign picture's side
constexpr int RUNE_BORROWED_PER = 5; // at most one sign in five is borrowed

#endif
