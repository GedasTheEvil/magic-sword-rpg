#ifndef RULE_NAMES_H
#define RULE_NAMES_H

#include <array>
#include <cstddef>
#include <cstdint>

// The names the rules and the tables share (plan tables-header-split): damage types, conditions, slots, skills, ranks,
// item kinds, and what an enchantment and a spell do.

// What a hit does damage with (plan monster-resistances, design.md Combat): physical (blows, shots, bites), the
// magic schools' and poison. A monster resists each by a percentage (a `resist_<type>` column each).
enum class DamageType : std::uint8_t { Physical, Fire, Air, Water, Earth, Poison, Body, Mind, Spirit, Light, Dark };
constexpr std::array<const char*, 11> DAMAGE_TYPE_NAMES =
	{"physical", "fire", "air", "water", "earth", "poison", "body", "mind", "spirit", "light", "dark"};
constexpr int DAMAGE_TYPES = static_cast<int>(DAMAGE_TYPE_NAMES.size());
constexpr int MAX_RESIST = 200; // a character's resistance (classes.tsv), MM's scale
constexpr int IMMUNE = 100; // a monster's resistance in percent: 100 takes none of that type
constexpr int WEAKEST = -100; // ...below 0 a weakness (plan bog-dead): that much more, down to this (twice the damage)

// A character's conditions (design.md Party; conditions.tsv, class_row.h): here for a monster's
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

// The party's path (plan path-choice), the third tier's choice: the Christian (Light) or the Pagan (Dark).
enum class Path : std::uint8_t { None, Light, Dark };
constexpr std::array<const char*, 3> PATH_NAMES = {"", "light", "dark"}; // a tier 3 class row's (classes.tsv)
constexpr std::array<const char*, 3> PATH_WORDS = {"", "christian", "pagan"}; // the party's: tables, talk, saves
// Whether each path has its own teacher of the rank, who teaches no other party: master of an elemental or a self
// school. Light and Dark have but one path each.
[[nodiscard]] constexpr bool taughtByPath(Skill skill, Rank rank) {
	return rank == Rank::Master && skill >= Skill::Fire && skill < Skill::Light;
}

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

#endif
