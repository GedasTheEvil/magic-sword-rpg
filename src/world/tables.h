#ifndef TABLES_H
#define TABLES_H

#include "map_lines.h"
#include "collision_box.h"
#include "surface.h"
#include "tsv.h"
#include "../core/paths.h"
#include "../model/model_info.h"
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The game's data tables (plan data-tables, design.md Items and Monsters): TSV files in content/tables/ (tsv.h) read
// into typed rows, every cell checked at load. Ids are fixed once a map or another table names them; names may change.
//
//   monsters.tsv       one row per tier of a family (rat, rat_giant, rat_plague)
//   decor.tsv          the models placed in maps (trees, rocks)
//   items/<kind>.tsv   a file per item kind, one id space over all of them
//   enchantments.tsv   the random bonuses on a base item ("of Fire")
//   buildings.tsv      the building screens behind the doors (plan village-npcs)
//   npcs.tsv           the people: inside a building, or walking a region (plans village-npcs, village-walkers)
//
// The files the rows name (models, textures, pictures) are checked by checkTableFiles, which bin/tablecheck and the
// game run.

constexpr const char* TABLES_DIR = CONTENT_DIR "tables";
// The texts a readable item names (plan invitation-letter): <TEXTS_DIR>/<group>/<id>.txt.
constexpr const char* TEXTS_DIR = CONTENT_DIR "texts";

// --- Monsters ---

// The clip lists of model_info.h a monster model has, by name.
enum class ClipSet : std::uint8_t {
	Monster,
	SandBurrower,
	Ranged,
	Thrower,
	Roller,
	Ambush,
	AmbushHop,
	Entombed,
	EntombedRanged,
	Coiled,
	Floating,
	Villager,
	Animal,
	Rising
};
constexpr std::array<const char*, 14> CLIP_SET_NAMES = {
	"monster",
	"sand_burrower",
	"ranged",
	"thrower",
	"roller",
	"ambush",
	"ambush_hop",
	"entombed",
	"entombed_ranged",
	"coiled",
	"floating",
	"villager",
	"animal",
	"rising"
};
const ClipFiles& clipFiles(ClipSet set);
// The folder under media/models/ and media/textures/ a monster's model and texture are in: "villagers" for the
// villager clip set (plan village-walkers: a villager attacked is a monster), else "monsters".
const char* modelFolder(ClipSet set);

// What a hit does damage with (plan monster-resistances, design.md Combat): physical (blows, shots, bites), the
// magic schools' and poison. A monster resists each by a percentage (a `resist_<type>` column each).
enum class DamageType : std::uint8_t { Physical, Fire, Air, Water, Earth, Poison, Body, Mind, Spirit, Light, Dark };
constexpr std::array<const char*, 11> DAMAGE_TYPE_NAMES =
	{"physical", "fire", "air", "water", "earth", "poison", "body", "mind", "spirit", "light", "dark"};
constexpr int DAMAGE_TYPES = static_cast<int>(DAMAGE_TYPE_NAMES.size());
constexpr int MAX_RESIST = 200; // a character's resistance (classes.tsv), MM's scale
constexpr int IMMUNE = 100; // a monster's resistance in percent: 100 takes none of that type
constexpr int WEAKEST = -100; // ...below 0 a weakness (plan bog-dead): that much more, down to this (twice the damage)

constexpr int TIERS = 3; // MM's families of three: base, stronger, strongest

// How a monster takes the party (plan monster-combat, design.md Combat): `peaceful` never starts a fight (attacking one
// turns its kind that sees it), `territorial` attacks once the party comes within its reach, `hostile` rushes the party
// once it notices it. `timid` (plan village-animals: the farm animals and the birds) never fights: a hit, or the party
// within its `shy` metres, makes it flee; it never turns hostile.
enum class Temper : std::uint8_t { Peaceful, Territorial, Hostile, Timid };
constexpr std::array<const char*, 4> TEMPER_NAMES = {"peaceful", "territorial", "hostile", "timid"};
// When it flees: `reckless` never, `wary` below 25 % health, `coward` below 50 %.
enum class Nerve : std::uint8_t { Reckless, Wary, Coward };
constexpr std::array<const char*, 3> NERVE_NAMES = {"reckless", "wary", "coward"};

// The `box` column of the monster and decor tables (plan object-collision): `W D H` metres (width along the model's
// x, depth along its z, height up from its origin), `W D H X Z` with its middle off the origin, `none` for a thing
// that blocks nothing; empty: the box round the model's frame 0. Several boxes split by `;` (plan village-buildings:
// a gate's two towers with the way open between them).
struct BoxColumn {
	bool solid = true;
	std::vector<CollisionBox> boxes; // empty: the one from the model
};

// A character's conditions (design.md Party; conditions.tsv, party_tables.h): here for a monster's
// `inflicts` and a cure spell's `condition`.
enum class Condition : std::uint8_t {
	Good,
	Weak,
	Afraid,
	Poisoned,
	Diseased,
	Cursed,
	Insane,
	Paralysed,
	Unconscious,
	Dead,
	Stoned
};
constexpr std::array<const char*, 11> CONDITION_NAMES = {
	"good",
	"weak",
	"afraid",
	"poisoned",
	"diseased",
	"cursed",
	"insane",
	"paralysed",
	"unconscious",
	"dead",
	"stoned"
};
constexpr int CONDITIONS = static_cast<int>(CONDITION_NAMES.size());

// A condition a monster's hit gives, by a percent chance (plan party-conditions); Good: none.
struct Inflicts {
	Condition condition = Condition::Good;
	int percent = 0;
};

struct MonsterRow {
	std::string id, name;
	std::string family; // the base tier's id; the others start with it and `_`
	int tier = 1; // 1 to TIERS; tier 1's id is the family
	std::string model; // media/models/<modelFolder>/<model>.md3 (or .glb) and its clips
	std::string texture; // media/textures/<modelFolder>/<texture>.png; default: the model's
	float size = 1.f; // the largest dimension, metres (the model is drawn unit size, then scaled)
	float facingDeg = 0.f; // turns the model to look forward (anticlockwise from above)
	ClipSet clips = ClipSet::Monster;
	BoxColumn box; // what blocks the party while it lives (plan object-collision)
	// Combat numbers as MM's, data until the combat plan gives them meaning.
	int hp = 1, armour = 0, attack = 0;
	Dice damage;
	float speed = 0.f; // metres a second
	int xp = 0;
	std::array<int, DAMAGE_TYPES> resist{}; // by DamageType, percent of that damage ignored, WEAKEST to IMMUNE
	// Behaviour (plan monster-combat, design.md Combat).
	Temper temper = Temper::Hostile;
	Nerve nerve = Nerve::Reckless;
	float sight = 15.f; // metres: it notices the party this near, in sight
	float reach = 1.5f; // metres from its middle to the party's: its bite reaches; a territorial one's trigger too
	Dice gold; // what its corpse gives
	int treasurePercent = 0, treasureLevel = 0; // the chance and MM's treasure level of its item (plan monster-loot)
	bool flies = false; // bats: fly at a height, swoop to bite; a timid one (a bird) walks and takes wing to flee
	float shy = 0.f; // metres: a timid one flees the party this near, in sight (plan village-animals); 0 never
	float wander = 0.f; // metres round its place it wanders; 0 stays
	bool undead = false; // the walking dead (plan magic-normal-spells: Turn Undead)
	bool animal = false; // a beast: not hunted in a sacred forest (plan reputation)
	bool pack = false; // noticing the party, it brings its kin near it along (plan wolves)
	// Plan bog-dead: lies hidden (clips `rising`: in the mud, under water) until the party is this near, in sight, or
	// hits it: then it stands up and fights; 0: it stands from the start.
	float rise = 0.f; // metres
	float hover =
		0.f; // metres a flyer floats over the ground or the water, never swooping (a ghost); 0: flies as a bat
	float opacity = 1.f; // below 1 see-through: drawn blended after the water, with a pale light, no shadow
	// Plan village-guards: a bow (or another shot): from past its reach to this many metres off, in sight.
	Dice shot; // its damage
	float shotRange = 0.f; // metres; 0: it never shoots
	// Plan monster-spells: a shot of any type but physical is a spell: a glowing ball that always lands, its damage cut
	// by the character's resistance to the type.
	DamageType shotType = DamageType::Physical;
	std::string shotName; // a spell's: "Cold breath"
	Inflicts shotInflicts; // the shot's own condition and break percent, not the bite's
	int shotBreaks = 0;
	[[nodiscard]] bool casts() const { return shotRange > 0.f && shotType != DamageType::Physical; }
	int breaks = 0; // percent: a hit that lands breaks one of the victim's worn items (plan repair-skill); 0 never
	Inflicts inflicts; // plan party-conditions: a hit that lands gives the victim this condition by the percent
	int line = 0;
};

// --- Decor ---

// A flame a decor model carries (plan map-indoor): its fire and its light (render/fire.h, Lighting).
enum class FlameKind : std::uint8_t {
	None,
	Torch,
	Brazier,
	Lamp,
	Smoke,
	Chimney
}; // Smoke: a fire inside, no light, through the roof (plan pirtis); Chimney: the same, out of a chimney (plan banya)
constexpr std::array<const char*, 6> FLAME_NAMES = {"", "torch", "brazier", "lamp", "smoke", "chimney"};

struct DecorRow {
	std::string id, name; // name: what a look shows ("Oak")
	std::string model; // media/models/decor/<model>.md3, in metres
	std::string texture; // media/textures/decor/<texture>.png; default: the model's
	FlameKind fire = FlameKind::None; // the flame it carries, drawn and lit wherever it stands
	float fireX = 0.f, fireY = 0.f, fireZ = 0.f; // where, metres in the model's frame (y up, before its yaw)
	BoxColumn box; // what blocks the party (plan object-collision)
	float speed = 0.f; // frames a second of a model that moves by itself (plan windmill-sails); 0: the model's default
	bool floats = false; // a boat (plan town-props): outdoors its origin lies on the water, not on the bed
	int line = 0;
};

// The textures of indoor maps' walls, floors and ceilings (plan map-indoor, textures.tsv; `tex` in a map names a
// row). picture: media/textures/<picture>.png, default indoor/<id>, with its normal map <picture>_n.png beside it.
// surface: the ground it is for the footsteps.
struct TextureRow {
	std::string id;
	std::string picture;
	SurfaceKind surface = SurfaceKind::Rock;
	int line = 0;
};

// --- Items ---

constexpr int MAX_TREASURE_LEVEL = 6; // MM's treasure levels: the range an enchantment rolls at

enum class ItemKind : std::uint8_t {
	Melee,
	Ranged,
	Armour,
	Jewellery,
	Reagent,
	Potion,
	Quest,
	Book,
	Misc,
	Rune,
	Scroll
};
constexpr int ITEM_KINDS = 11;
// The files in content/tables/items/, by ItemKind.
constexpr std::array<const char*, ITEM_KINDS> ITEM_KIND_FILES =
	{"melee", "ranged", "armour", "jewellery", "reagents", "potions", "quest", "books", "misc", "runes", "scrolls"};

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

// The paper doll's slots (MM7's). A two-handed weapon covers the off hand too; a ring goes in any of RING_SLOTS.
enum class Slot : std::uint8_t { MainHand, OffHand, Ranged, Head, Body, Cloak, Belt, Hands, Feet, Neck, Ring };
constexpr std::array<const char*, 11> SLOT_NAMES =
	{"main_hand", "off_hand", "ranged", "head", "body", "cloak", "belt", "hands", "feet", "neck", "ring"};
constexpr int RING_SLOTS = 6;

// Every skill of design.md (Party): weapons, armour, magic schools, misc. An item names a weapon or armour skill
// (at the item's rank or above: plan item-skill-ranks); content/tables/skills.tsv has a row for each (plan
// party-stats). Ids stay fixed: the tables name them.
enum class Skill : std::uint8_t {
	None,
	Sword,
	Dagger,
	Axe,
	Spear,
	Mace,
	Staff,
	Bow,
	Crossbow,
	LightArmour,
	MediumArmour,
	HeavyArmour,
	Shield,
	Fire,
	Air,
	Water,
	Earth,
	Spirit,
	Mind,
	Body,
	Light,
	Dark,
	Alchemy,
	IdentifyItem,
	Repair,
	Merchant,
	Perception,
	DisarmTraps,
	Bodybuilding,
	Meditation,
	Learning,
	Armsmaster,
	IdentifyMonster
};
constexpr std::array<const char*, 33> SKILL_NAMES = {
	"",
	"sword",
	"dagger",
	"axe",
	"spear",
	"mace",
	"staff",
	"bow",
	"crossbow",
	"light_armour",
	"medium_armour",
	"heavy_armour",
	"shield",
	"fire",
	"air",
	"water",
	"earth",
	"spirit",
	"mind",
	"body",
	"light",
	"dark",
	"alchemy",
	"identify_item",
	"repair",
	"merchant",
	"perception",
	"disarm_traps",
	"bodybuilding",
	"meditation",
	"learning",
	"armsmaster",
	"identify_monster"
};
constexpr int SKILLS = static_cast<int>(SKILL_NAMES.size()); // None too: an array by Skill has its unused slot 0
// The magic schools are the skills Fire to Dark, in order: a resistance each.
constexpr int MAGIC_SCHOOLS = 9;
[[nodiscard]] constexpr int schoolIndex(Skill school) {
	return static_cast<int>(school) - static_cast<int>(Skill::Fire);
}

// A skill's rank: a trainer teaches the next once its level is high enough (skill_ranks.tsv, plan party-stats).
enum class Rank : std::uint8_t { Normal, Expert, Master, Grandmaster };
constexpr std::array<const char*, 4> RANK_NAMES = {"normal", "expert", "master", "grandmaster"};
constexpr int RANKS = static_cast<int>(RANK_NAMES.size());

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
	std::string lies; // a quest item (plan promotion-quests): the decor row an `item` line of a map draws; empty: none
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

// What an enchantment does (its effects in play: the combat plan). The damage effects are a weapon's alone.
enum class Effect : std::uint8_t {
	Might,
	Intellect,
	Personality,
	Endurance,
	Accuracy,
	Speed,
	HitPoints,
	SpellPoints,
	Armour,
	ResistFire,
	ResistAir,
	ResistWater,
	ResistEarth,
	ResistPoison,
	ResistBody,
	DamageFire,
	DamageAir,
	DamageWater,
	DamageEarth
};
constexpr std::array<const char*, 19> EFFECT_NAMES = {
	"might",
	"intellect",
	"personality",
	"endurance",
	"accuracy",
	"speed",
	"hit_points",
	"spell_points",
	"armour",
	"resist_fire",
	"resist_air",
	"resist_water",
	"resist_earth",
	"resist_poison",
	"resist_body",
	"damage_fire",
	"damage_air",
	"damage_water",
	"damage_earth"
};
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

// --- Buildings and people (plan village-npcs) ---

// A ride a stable sells (plan coach): to the door of the building `stable` in `region` (its directory in
// content/maps/).
struct CoachRoute {
	std::string region, stable;
	int days = 1;
	int gold = 0; // the party's fare
	std::string needs; // the quest that opens it once done (plan travel-locks); empty: open
	std::uint8_t weekdays = 0; // the days it runs (plan coach-schedules): bit N is weekdayOf's N
	[[nodiscard]] bool runsOn(int weekday) const { return (weekdays >> weekday & 1) != 0; }
};

// A building screen behind a door (`door X Z screen ID`, design.md Links): its name and what shows before anyone is
// picked (MM's building screens).
struct BuildingRow {
	std::string id, name;
	std::string text; // the screen's text before a person is picked; with nobody inside, all it shows
	std::vector<CoachRoute> coaches; // `coach`: REGION STABLE DAYS GOLD WEEKDAYS, several apart by `;`
	int cure = 0; // the herb woman's price to cure the party's ills (plan party-conditions); 0: not offered
	int heal = 0, donate = 0; // a church's or temple's prices in gold (plan church-temple); 0: not offered
	int steam = 0; // a bathhouse's price for the party's steam bath (plan pirtis); 0: not offered
	int line = 0;
};

// A person of the world (plans village-npcs, village-walkers): inside a building (its screen shows them) or walking
// a region (`walker ID X Z ...` in region.map: a model).
struct NpcRow {
	std::string id, name; // name: "Vaidotas"
	std::string role; // what they are, under the name: "the elder"
	std::string info; // who they are: a right-click on their talk portrait
	std::string portrait; // media/textures/npcs/<portrait>.png; default: the id
	std::string building; // a buildings.tsv row; empty: a walker
	std::string talk; // content/talk/<talk>.txt (talk.h); default: the id
	std::string model; // a walker's: media/models/villagers/<model>.glb (walk and idle); empty: inside only
	std::string texture; // media/textures/villagers/<texture>.png; default: the model's
	float size = 1.75f; // a walker's height, metres (the model is drawn unit size, then scaled)
	float facingDeg = 0.f; // turns the model to look forward (as monsters.tsv's)
	float speed = 1.2f; // a walker's pace, metres a second
	std::string fights; // the monsters.tsv row a walker fights as once attacked (plan village-guards)
	// The tongues they speak (plan languages; knowledge.tsv rows): the party talks with them while a conscious member
	// knows one. Default: Baltic, the land's.
	std::vector<std::string> speaks{"baltic"};
	int line = 0;
};

// --- The months (plan calendar) ---

// A month of the calendar (world/calendar.h: their lengths), in the year's order: its Lithuanian name and the game's
// ("Of Cuckoos": the Lithuanian name in English). Exactly MONTHS rows.
struct MonthRow {
	std::string id; // the English month: "may"
	std::string lithuanian; // "Gegužė"
	std::string name; // "Of Cuckoos"
	int line = 0;
};

// --- The weekdays (plan weekdays) ---

// A day of the week, Monday first: its Lithuanian name and the game's ("Third Day"). Exactly WEEKDAYS rows.
struct WeekdayRow {
	std::string id; // the English day: "monday"
	std::string lithuanian; // "Pirmadienis"
	std::string name; // "First Day"
	int line = 0;
};

// --- Factions (plan reputation, design.md Reputation) ---

// Whom a region belongs to (its `faction` line): the party has a reputation with each (src/rules/reputation.h).
struct FactionRow {
	std::string id; // "baltic"
	std::string name; // "the Balts"
	int line = 0;
};

// --- Traps (plan traps-secret-doors, design.md Maps) ---

struct TrapRow {
	std::string id, name;
	std::string inChest; // the hint's words of it on a chest: "a poisoned needle in the lock"
	DamageType type = DamageType::Physical;
	Dice damage; // rolled for each it hits
	bool party = false; // it hits everybody, not only who opens the chest
	std::optional<Condition> condition; // what a hit leaves
	int line = 0;
};

// --- Monster conditions ---

// A timed condition on a monster (plans monster-condition-timers, monster-conditions), real seconds; Monsters::update
// counts them down. A new one adds a value, its name, its phrase and its effect in the queries of monsters.h (canAct,
// helpless, speedFactor, recoveryFactor, flees(m), calmed).
// Turned: Turn Undead (plan magic-normal-spells). Wasting: a wasting oil's drain (plan alchemy-elements): it loses
// Monster::waste health a WASTE_TICK. Slowed: walks at 1 / Monster::slow of its speed, twice as long between two blows.
// Stunned, Held: it stands and does nothing. Frightened: it flees, a hit ends it. Calmed: it leaves the party alone and
// goes home, a hit on it ends it.
enum class MonsterCondition : std::uint8_t { Turned, Wasting, Slowed, Stunned, Held, Frightened, Calmed, Count };
constexpr size_t MONSTER_CONDITIONS = static_cast<size_t>(MonsterCondition::Count);
constexpr std::array<const char*, MONSTER_CONDITIONS>
	MONSTER_CONDITION_NAMES{"Turned", "Wasting", "Slowed", "Stunned", "Held", "Frightened", "Calmed"};
// The names spells.tsv's `condition` gives those a spell can bring; the others none.
constexpr std::array<const char*, MONSTER_CONDITIONS>
	MONSTER_CONDITION_IDS{"turned", "wasting", "slowed", "stunned", "held", "frightened", "calmed"};

// --- Spells (plan magic-normal-spells, design.md Magic) ---

// Whom a spell is cast on: one monster (aimed as an attack), the whole party, one character (a portrait's click), or
// none (it works round the party: Sparks, Tremor, Turn Undead).
enum class SpellTarget : std::uint8_t { Monster, Party, Character, None };
constexpr std::array<const char*, 4> SPELL_TARGET_NAMES = {"monster", "party", "character", "none"};
// What a spell does; its numbers by the caster's rank are the row's (src/rules/magic.h reads them).
enum class SpellEffect : std::uint8_t {
	Light, // a light round the party (Torchlight): size the radius, metres
	Resist, // the school's resistance up: amount per level
	Bolt, // a missile that never misses: amount the damage
	FarSight, // monsters on the minimap; the rank shows more
	FeatherFall, // no fall damage
	Sparks, // a fan of balls bouncing off walls: amount each ball's damage, size the balls
	MaxHealth, // maximum health up (Life Water): amount
	StoneSkin, // armour class up: amount
	Tremor, // every monster on the ground near: amount the damage, size the radius
	SeeLife, // a monster's health (and from expert its states) on its info screen
	Bless, // attack up: amount
	TurnUndead, // the undead in sight flee; amount the damage (master up)
	// cures its `condition` set in at most size minutes per level ago (no size: any age); with a length it guards
	// against it so long (plan fight-damage-paths: one effect, Steady Mind and Cure Weakness rows)
	Cure,
	MaxMana, // maximum mana up (Strong Mind): amount
	Heal, // health back: amount (its percent of the maximum too)
	Might, // might up: amount (the Potion of might, plan alchemy-elements; no spell has it yet)
	Damage, // a blow's and a shot's damage up: amount (a potion's, plan alchemy-master; Battle Song, plan magic-expert)
	// Plan magic-expert-effects:
	Ring, // every monster near, flyers too: amount the damage, size the radius
	Burst, // a bolt that goes off where it hits: amount the damage, size the radius, metres
	Coat, // the school's damage on the target's worn weapons (Item::coat): amount
	Haste, // speed points off every recovery: amount; each is weak when it ends
	MissileGuard, // percent off what a monster's missile does: amount
	Cone, // every monster in sight ahead: amount the damage, size the reach, metres
	HoldSoul, // no blow kills: health stops above the death
	Regen, // health back every REGEN_MINUTES (afflictions.h): amount
	WaterWalk, // the party walks over deep water (OutdoorGround, movement.h; plan water-walk)
	// Plan monster-conditions: a bolt without damage that brings its `condition` (SpellRow::afflicts) for its length; a
	// slow's divisor is the size.
	Afflict,
	RegenMana, // mana back every REGEN_MINUTES: amount (a potion's, plan alchemy-grey; no spell has it yet)
	// Plan magic-master:
	Rain, // balls out of the open sky round the target: amount each one's damage, size the balls
	Sight, // every monster in sight ahead, under a roof alone: amount the damage, size the reach, metres
	Cloak, // every hostile monster near is hurt again and again: amount the damage, size the radius
	Strike, // lands at once on a target in sight, nothing flies: amount the damage, size the reach (none: a shot's)
	Unseen, // no monster notices the party, until it harms one or opens a chest
	WayHome, // to a town the party has been to (homeTowns, travel.h)
	// Plan magic-master-self:
	Raise, // one dead at most size minutes per level (no size: any time) stands up, 1 health, weak
	Share, // the living ones' health in one pot, the amount added, dealt out evenly
	AfflictAll, // its `condition` on every enemy in sight ahead for its length: size the reach, metres
	Ward // keeps off the conditions monsters and traps give: amount how many
};
constexpr std::array<const char*, 38> SPELL_EFFECT_NAMES = {
	"light",  "resist",		"bolt",	   "far_sight",	  "feather_fall", "sparks",		   "max_health", "stone_skin",
	"tremor", "see_life",	"bless",   "turn_undead", "cure",		  "max_mana",	   "heal",		 "might",
	"damage", "ring",		"burst",   "coat",		  "haste",		  "missile_guard", "cone",		 "hold_soul",
	"regen",  "water_walk", "afflict", "regen_mana",  "rain",		  "sight",		   "cloak",		 "strike",
	"unseen", "way_home",	"raise",   "share",		  "afflict_all",  "ward"
};
// A spell's number at one rank: base + perLevel rolled once per skill level (MM's "per level"), + percent of the
// target's maximum health. `set` false: the spell has none at that rank.
struct SpellAmount {
	bool set = false;
	Dice base, perLevel;
	int percent = 0;
};
// A spell's length at one rank, game minutes: minutes + perLevel per skill level. `set` false: it does not last.
struct SpellLength {
	bool set = false;
	int minutes = 0, perLevel = 0;
};
// A school's spells in the spellbook's 3 x 4 grid, after the school's picture: its rows in spells.tsv's order, each a
// fixed slot (design.md Magic).
constexpr int SPELLBOOK_SLOTS = 11;
struct SpellRow {
	std::string id, name;
	Skill school = Skill::Fire; // a magic skill (skills.tsv's group magic)
	Rank rank = Rank::Normal; // the school's rank the spell needs
	int mana = 0;
	std::array<float, RANKS> recovery{}; // seconds the caster waits after it, by the caster's rank
	SpellTarget target = SpellTarget::None;
	std::optional<Rank> partyFrom; // a character spell that takes the whole party from this rank up
	SpellEffect effect = SpellEffect::Light;
	Condition condition = Condition::Good; // a Cure's: the condition it cures
	// Plan monster-conditions: what an Afflict brings on its target, a damage spell on each monster it hurts, for the
	// spell's length.
	std::optional<MonsterCondition> afflicts;
	std::array<SpellAmount, RANKS> amount{}; // by the caster's rank
	std::array<std::optional<float>, RANKS> size{}; // radius, balls, minutes: by effect
	std::array<SpellLength, RANKS> length{};
	std::string text; // what it does, a sentence (its info box)
	std::string icon; // media/textures/spells/<icon>.png; default: the id
	int line = 0;
};

// --- The tables ---

// --- Alchemy (plan alchemy-base, design.md Alchemy) ---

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

// A mix: two inputs (item ids, either order) make the result (a potion), the brewer's Alchemy at the rank or above;
// no rank (`none`): anyone, no skill (a reagent in an empty bottle).
struct AlchemyRow {
	std::string input1, input2, result;
	std::optional<Rank> rank;
	int line = 0;
};

struct Tables {
	std::vector<MonsterRow> monsters;
	std::vector<DecorRow> decor;
	std::vector<TextureRow> textures;
	std::vector<ItemRow> items;
	std::vector<EnchantmentRow> enchantments;
	std::vector<BuildingRow> buildings;
	std::vector<NpcRow> npcs;
	std::vector<MonthRow> months; // the year's twelve, in order (plan calendar)
	std::vector<WeekdayRow> weekdays; // the week's seven, Monday first (plan weekdays)
	std::vector<FactionRow> factions; // plan reputation
	std::vector<TrapRow> traps; // plan traps-secret-doors
	std::vector<SpellRow> spells; // plan magic-normal-spells
	std::vector<AlchemyRow> alchemy; // plan alchemy-base
	std::vector<RuneSignRow> runeSigns; // plan letters-runes
	// What the readable items say (plan invitation-letter): by text id, its paragraphs apart by '\n'.
	std::map<std::string, std::string, std::less<>> texts;

	[[nodiscard]] const MonsterRow* monster(std::string_view id) const;
	[[nodiscard]] const DecorRow* decorRow(std::string_view id) const;
	[[nodiscard]] const TextureRow* texture(std::string_view id) const;
	[[nodiscard]] const ItemRow* item(std::string_view id) const;
	[[nodiscard]] const EnchantmentRow* enchantment(std::string_view id) const;
	[[nodiscard]] const BuildingRow* building(std::string_view id) const;
	[[nodiscard]] const NpcRow* npc(std::string_view id) const;
	[[nodiscard]] const SpellRow* spell(std::string_view id) const;
	[[nodiscard]] const FactionRow* faction(std::string_view id) const;
	[[nodiscard]] const TrapRow* trap(std::string_view id) const;
	// A rune sign's row index, its atlas cell; -1: none.
	[[nodiscard]] int runeSign(std::string_view id) const;
	// The mix of the two (either order); null: none (it explodes, alchemy.h).
	[[nodiscard]] const AlchemyRow* mix(std::string_view a, std::string_view b) const;
	// The text of that id; empty: none.
	[[nodiscard]] std::string_view textOf(std::string_view id) const;
	// The people inside building `id`, in the table's order.
	[[nodiscard]] std::vector<const NpcRow*> peopleIn(std::string_view id) const;
};

// One file's rows from its text, its errors into `errors` (each table checks its own: ids unique in the file, a
// family's tiers, a slot's covers, an effect's group).
std::vector<MonsterRow> parseMonsters(std::string_view text, MapErrors& errors);
std::vector<DecorRow> parseDecor(std::string_view text, MapErrors& errors);
std::vector<TextureRow> parseTextures(std::string_view text, MapErrors& errors);
std::vector<ItemRow> parseItems(std::string_view text, ItemKind kind, MapErrors& errors);
std::vector<EnchantmentRow> parseEnchantments(std::string_view text, MapErrors& errors);
// A coach to a building that is not in the table is an error on its row.
std::vector<BuildingRow> parseBuildings(std::string_view text, MapErrors& errors);
// The people; a building that is not in `buildings` is an error on its row.
std::vector<NpcRow> parseNpcs(std::string_view text, const std::vector<BuildingRow>& buildings, MapErrors& errors);

// The rune signs (rune_signs.tsv, plan letters-runes): id, meaning, origin; at most one in RUNE_BORROWED_PER borrowed.
std::vector<RuneSignRow> parseRuneSigns(std::string_view text, MapErrors& errors);
// A rune item's `signs` cell: sign ids apart by spaces, a `+` before the dominant one (`sun +fire tree`); none: a
// token that is not an id.
std::optional<std::vector<RuneMark>> parseRuneMarks(std::string_view text);

// The months: twelve rows, January first (their ids `january` to `december`, in order).
std::vector<MonthRow> parseMonths(std::string_view text, MapErrors& errors);
// The weekdays (plan weekdays): seven rows, Monday first (their ids `monday` to `sunday`, in order).
std::vector<WeekdayRow> parseWeekdays(std::string_view text, MapErrors& errors);
std::vector<FactionRow> parseFactions(std::string_view text, MapErrors& errors);
std::vector<TrapRow> parseTraps(std::string_view text, MapErrors& errors); // plan traps-secret-doors
// The `faction` line of a map's header (plan reputation) names a row of factions.tsv; one inherited is checked where it
// is written.
void checkFaction(const MapHeader& header, const Tables& tables, MapErrors& errors);
// The spells (plan magic-normal-spells): a magic school, a rank, the per-rank cells (four values apart by spaces, one
// value for every rank, `-` none at a rank): amount `BASE:PER_LEVEL[:PERCENT]` (dice), size a number, length
// `MINUTES:PER_LEVEL`. src/world/spell_table.cpp.
std::vector<SpellRow> parseSpells(std::string_view text, MapErrors& errors);
// A spell's cell of one rank's amount, size or length (`4:1d3`, `6`, `60:5`); none: not one.
std::optional<SpellAmount> parseSpellAmount(std::string_view text);
std::optional<SpellLength> parseSpellLength(std::string_view text);

// The mixes (alchemy.tsv, plan alchemy-base): inputs and result items of `tables` (the result a potion), a rank or
// `none`, each pair once (either order).
std::vector<AlchemyRow> parseAlchemy(std::string_view text, const Tables& tables, MapErrors& errors);

// Adds one kind's items to `tables`; an id another file already has is an error (one id space over the kinds). A
// reagent's plant not in `tables.decor` is an error on its row (plan foraging).
void addItems(Tables& tables, std::vector<ItemRow> rows, MapErrors& errors);

// A text file's paragraphs (plan invitation-letter): its lines joined by spaces, a blank line between two paragraphs,
// `#` lines left out; the paragraphs apart by '\n'.
std::string parseText(std::string_view text);

// Loads every table under `dir` (TABLES_DIR), and the items' texts from `textsDir` (a missing one is an error on the
// item's row); its errors as `dir/items/melee.tsv:12: damage: '3x4' is not dice`.
std::optional<Tables>
loadTables(const std::string& dir, std::vector<std::string>& errors, const std::string& textsDir = TEXTS_DIR);

// The files the rows name, under `mediaDir` (MEDIA_DIR): models (a monster's required clips too), textures, inventory
// pictures (their grid size too). A missing one is an error with the row's file and line.
void checkTableFiles(
	const Tables& tables,
	const std::string& tablesDir,
	const std::string& mediaDir,
	std::vector<std::string>& errors
);

#endif
