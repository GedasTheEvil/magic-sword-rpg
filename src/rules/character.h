#ifndef CHARACTER_H
#define CHARACTER_H

#include "bounty_row.h"
#include "inventory.h"
#include "party_names.h"
#include "../world/rule_names.h"
#include <array>
#include <bitset>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// The party's characters and their rules (plan party-stats, design.md Party), GL-free: the party bar (plan party-ui),
// the creation screen (plan party-create) and the inventory screen (plan inventory-screen) show and change them.
// Each rule is a pure function of the tables and the character.

constexpr int PARTY_SIZE = 4;

// The paper doll's positions: a slot each, the rings six (Slot::Ring and the five after it).
constexpr int DOLL_POSITIONS = static_cast<int>(Slot::Ring) + RING_SLOTS;
[[nodiscard]] constexpr Slot slotOf(int position) {
	return position >= static_cast<int>(Slot::Ring) ? Slot::Ring : static_cast<Slot>(position);
}

// A spell's effect that lasts (plan magic-normal-spells, design.md Magic): on a character (Stone Skin, Bless, a
// resistance, Life Water; a potion's: might, a resistance) or on the whole party (Torchlight, Far Sight, Feather Fall,
// See Life), until a game time. Casting the same spell again renews it; resting ends none early. Saved once saves exist
// (a new tag).
struct Buff {
	// What gave it: a spell (spells.tsv's id) or the potion drunk (its item's id, plan alchemy-elements).
	std::string spell;
	SpellEffect effect = SpellEffect::Light;
	Skill school = Skill::None; // its spell's school: a Resist's resistance
	Rank rank = Rank::Normal; // the caster's rank: Far Sight and See Life show more by it, Light shines wider
	int amount = 0; // what it adds (armour class, attack, maximum health or mana, resistance); Light: its radius
	double until = 0.0; // game minutes (GameTime::minutes): it ends then
	Condition condition = Condition::Good; // a Cure's guard: the condition it keeps off (plan fight-damage-paths)
};

struct Character {
	std::string name;
	int portrait = 0; // 0 to PORTRAITS-1 (plan portraits)
	Sex sex = Sex::Male;
	std::string classId; // its class row: the class and its promotion tier
	Homeland homeland = Homeland::Baltic; // plan class-homelands: its names and what it knows from birth
	std::array<int, ATTRIBUTES> attributes{};
	int age = 0; // shown only, no ageing yet (plan character-stats-page)
	int level = 1;
	std::int64_t experience = 0;
	int skillPoints = 0;
	std::array<SkillLevel, SKILLS> skills{}; // by Skill, as learned and raised (saved)
	std::array<int, SKILLS> skillBonus{}; // by Skill, the class's (plan tier3-perks); set by updateMaxima, not saved
	// By DamageType, the class's flat percentages (plan light-path-resistances); set by updateMaxima, not saved.
	std::array<int, DAMAGE_TYPES> flatResist{};
	std::array<int, SKILLS> aid{}; // by Skill, the hired help's (plan hirelings); set by applyHelp, not saved
	int health = 0, healthMax = 0, mana = 0, manaMax = 0;
	std::bitset<CONDITIONS> conditions; // Good is none set
	std::array<int, RESISTANCES>
		resist{}; // the base, by Resistance: the class's; gear adds (resistance, character_stats.h)
	std::array<Item, DOLL_POSITIONS> doll; // the item at its own position; a covered one stays empty
	InventoryGrid inventory;
	// Its awards (plan awards-page): quest, promotion and knowledge ids of awards.tsv, in the order earned (a knowledge
	// is the character's own: plan knowledge-per-person). Saved with the character once saves exist (a new tag,
	// AGENTS.md's save rule).
	std::vector<std::string> awards;
	// Magic (plan magic-normal-spells): the spells it knows (spells.tsv ids, in the order learned), the one Z casts
	// (empty: none), its buffs, and the game minute each condition set in (Cure Weakness asks how long ago).
	std::vector<std::string> spells;
	std::string quickSpell;
	std::vector<Buff> buffs;
	std::array<double, CONDITIONS> conditionSince{};

	[[nodiscard]] int attribute(Attribute a) const { return attributes[static_cast<size_t>(a)]; } // the base
	// What every effect of a skill reads: its level with the class's bonus, which does nothing on one not known, and
	// the hired help's, which does (they work for the party: the helper's level, at normal). These add up. No item has
	// a skill bonus yet: it goes in here too, of several worn ones to the same skill only the highest (plan
	// skill-info-box).
	[[nodiscard]] SkillLevel skill(Skill s) const {
		SkillLevel known = skills[static_cast<size_t>(s)];
		if (known.level > 0)
			known.level += skillBonus[static_cast<size_t>(s)];
		known.level += aid[static_cast<size_t>(s)];
		return known;
	}
	// As learned and raised: what the trainers, the skill points and the Skills page's level ask.
	[[nodiscard]] const SkillLevel& baseSkill(Skill s) const { return skills[static_cast<size_t>(s)]; }
};

// A new party's food in days (plan calendar, plan food-as-days): a few rests (rest.h).
constexpr int START_FOOD = 5;
// A new party's purse (plan knowledge-per-person, the user 2026-12-17): enough for one tongue.
constexpr int START_GOLD = 200;

// A quest's progress (plan village-quests): given by its giver, a kill goal met (it stays met), rewarded.
struct QuestProgress {
	bool given = false, met = false, done = false;
	std::string faction; // whose land it was given in (plan reputation); empty: nobody's, or an old save's
	std::set<std::string> pieces; // of a quest in stages, the pieces brought, by name (plan promotion-quests)
};

// How the party stands with a faction (plan reputation, reputation.h).
struct FactionStanding {
	int points = 0;
	int donations = 0; // in the donations' window...
	double donatedFrom = 0.0; // ...which began then (game minutes)
};

// A hired person (plan hirelings, hirelings.h): who, as what (hirelings.tsv), the calendar day they last cast.
struct Hireling {
	std::string npc, profession;
	int castDay = 0; // 0: never
};
// Where a follower was left to stay (plan hirelings): a map's folder name, the place on it.
struct SettledAt {
	std::string map;
	float x = 0.f, z = 0.f;
};
// What the hired ones save the party (applyHelp): food a rest, days a journey on foot.
struct HiredHelp {
	int meals = 0, days = 0;
};

// The party's fort (plan fort-buildings, fort.h). Who keeps a building of it: an npcs.tsv row of their own there, and
// the row they were before, gone from its place.
struct FortKeeper {
	std::string npc, from;
	[[nodiscard]] bool operator==(const FortKeeper&) const = default;
};
struct FortBook {
	std::map<std::string, FortKeeper> keepers; // by plot_buildings.tsv id, won for good: the building may not stand yet
	int chest = 0; // the taxes in the steward's chest, gold
	int week = 0; // the last First Day they came in (restockWeek, shops.h)
	InventoryGrid storage; // the dwelling's chest (storage.h)
};

// Where a trainer was met (plan party-notes, notes.h): the region's title, the part of its town, or which way out of
// it.
enum class TownPart : std::uint8_t {
	None,
	Middle,
	North, // clockwise, an eighth each
	NorthEast,
	East,
	SouthEast,
	South,
	SouthWest,
	West,
	NorthWest,
	OffNorth, // the same, outside the town
	OffNorthEast,
	OffEast,
	OffSouthEast,
	OffSouth,
	OffSouthWest,
	OffWest,
	OffNorthWest
};
constexpr std::array<const char*, 18> TOWN_PART_NAMES = {
	"none",
	"middle",
	"north",
	"north_east",
	"east",
	"south_east",
	"south",
	"south_west",
	"west",
	"north_west",
	"off_north",
	"off_north_east",
	"off_east",
	"off_south_east",
	"off_south",
	"off_south_west",
	"off_west",
	"off_north_west"
};
struct TrainerNote {
	std::string region;
	TownPart part = TownPart::None;
	[[nodiscard]] bool operator==(const TrainerNote&) const = default;
};
// What the party's notes hold besides its quests (plan party-notes): noted for every party, read by one with letters.
struct NoteBook {
	std::set<std::pair<std::string, std::string>> mixes; // the ones that worked: alchemy.tsv's input1, input2
	std::map<std::string, TrainerNote> trainers; // by npcs.tsv id: who teaches ranks, where last talked to
};

struct Party {
	std::array<Character, PARTY_SIZE> members;
	int gold = 0; // the purse, one for the party (a new one: START_GOLD)
	int food = START_FOOD; // days, one store for the party (plan food-as-days): a rest and a day on foot eat it
	std::map<std::string, QuestProgress> quests; // by quests.tsv id: the ones given or with a goal met
	// What the party bought from each shop (plan village-shops): by shops.tsv id, then item id, how many; the stock
	// less this is what is left, until the shop's next lot (restock, shops.h).
	std::map<std::string, std::map<std::string, int>> bought;
	// The week (restockWeek, shops.h) of the lot the party last saw at each shop, by shops.tsv id (plan
	// quest-goods-sold-out): `bought` counts in it. None: week 0.
	std::map<std::string, int> stockWeeks;
	std::map<std::string, FactionStanding> standing; // by factions.tsv id (plan reputation); none: 0
	Path path = Path::None; // the story's one choice (plan path-choice): set by choosePath (party_path.h), once
	std::vector<Hireling> hirelings; // plan hirelings: at most HIRELING_SLOTS
	std::vector<std::string> followers; // npcs.tsv ids: a quest's people walking with the party
	std::map<std::string, SettledAt> settled; // by npcs.tsv id: followers who stayed somewhere, not at their old place
	HiredHelp help; // set by applyHelp, not saved
	std::vector<Buff> buffs; // the whole party's (plan magic-normal-spells): light, far sight, feather fall, see life
	FortBook fort; // plan fort-buildings
	NoteBook notes; // plan party-notes
	BountyBook bounties; // plan monthly-bounties: each region's bounty now, what they brought
};

// --- Buffs (plan magic-normal-spells) ---

// What the character's buffs of `effect` add (a Resist's of `school` only): the strongest one's amount, a spell's and
// a potion's do not add up (plan alchemy-elements); 0 without one.
[[nodiscard]] int buffAmount(const Character& c, SpellEffect effect, Skill school = Skill::None);
// The one of them that counts; null without one.
[[nodiscard]] const Buff* strongestBuff(const Character& c, SpellEffect effect, Skill school = Skill::None);
// The name of what gave the buff, the spell's or the potion's; empty when the tables lack it.
[[nodiscard]] std::string buffName(const Tables& tables, const Buff& buff);
// The party's buff of `effect`; null without one.
[[nodiscard]] const Buff* partyBuff(const Party& party, SpellEffect effect);
// Adds `buff` to `to`, in place of one of the same spell (a cast again renews it).
void addBuff(std::vector<Buff>& to, Buff buff);
// Adds one cast's or drink's buffs, all of one name (plan alchemy-master), in place of every one of that name.
void addBuffs(std::vector<Buff>& to, const std::vector<Buff>& buffs);
// Ends every buff whose time is up at `now` (game minutes); the ids of the spells ended (once each), for the message
// line. Maximum health or mana that fell: updateMaxima clamps it.
std::vector<std::string> expireBuffs(Party& party, double now);
// Sets a condition and the game minute it set in (`now`); afraid is refused while a Steady Mind guards (false).
bool setCondition(Character& c, Condition condition, double now);

// --- Health, mana, conditions ---

// The bonus of an attribute's value (MM's stepped table).
[[nodiscard]] int attributeBonus(const PartyTables& tables, int value);
// The class's base plus, per level, its gain and the endurance bonus (at least 1 a level).
[[nodiscard]] int maxHealth(const PartyTables& tables, const ClassRow& row, int level, int endurance);
// As health with the casting attribute's bonus (the mean of both for Both); 0 for a class that does not cast.
[[nodiscard]] int maxMana(const PartyTables& tables, const ClassRow& row, int level, int intellect, int personality);
// --- The passive misc skills (plan passive-skills; MM7's rules, a skill's power: skillPower) ---

// Bodybuilding: its power times the class's health_gain, added to the maximum health; 0 when not known.
[[nodiscard]] int bodybuildingBonus(const ClassRow& row, const Character& c);
// Meditation: its power times the class's mana_gain, added to the maximum mana; 0 when not known or the class casts
// none.
[[nodiscard]] int meditationBonus(const ClassRow& row, const Character& c);
// Learning: the percent added to the experience the character gets, 9 + power; 0 when not known.
[[nodiscard]] int learningPercent(const Character& c);
// `xp` with the Learning bonus, rounded down.
[[nodiscard]] int learnedExperience(const Character& c, int xp);
// Gives the character `xp` (its Learning bonus on top); returns what it got.
int giveExperience(Character& c, int xp);
// Armsmaster (a melee weapon in hand: `armed`; unarmed and a shot get nothing, plan armsmaster-melee): the attack bonus
// (normal and up: level), the damage bonus (master: level, grandmaster: twice that, and the attack twice), the extra
// speed points off the recovery (expert and up: level).
[[nodiscard]] int armsmasterAttack(const Character& c, bool armed);
[[nodiscard]] int armsmasterDamage(const Character& c, bool armed);
[[nodiscard]] int armsmasterSpeed(const Character& c, bool armed);

// Sets healthMax and manaMax from the character's class, level and base attributes (no gear: a new character;
// with the gear: updateMaxima in character_stats.h).
void updateMaxima(const PartyTables& tables, Character& c);
// Moves the character to another class row (a promotion; plan tier3-perks): its base resistances by the rows'
// difference, its maxima counted anew over all its levels (MM's: the whole pool at once), health and mana up by what
// they gained. Whether it may (tier, quest) is the caller's to check.
void changeClass(const PartyTables& tables, Character& c, const ClassRow& to);

// The worst condition set (highest severity); Good when none is.
[[nodiscard]] Condition worstCondition(const PartyTables& tables, const std::bitset<CONDITIONS>& conditions);
// Unconscious at health 0 or below, dead at minus endurance or below; unconscious goes once health is above 0 again
// (dead stays: its cure is a plan's).
void updateHealthConditions(Character& c);
// Takes `amount` health (at least 0), then updates the health conditions: the one way damage lands (plan portraits:
// the debug key and --hurt until combat; the portrait's hurt face follows the loss).
void loseHealth(Character& c, int amount);

// --- Selection (plan party-ui) ---

// Whether the character is conscious (plan knowledge-per-person): not unconscious, dead, stoned or paralysed.
[[nodiscard]] bool conscious(const Character& c);
// Whether the character can act: its worst condition below unconscious in severity (unconscious, dead, stoned cannot).
[[nodiscard]] bool canAct(const PartyTables& tables, const Character& c);
// The selected character after `wanted` was asked for (a key 1 to 4, a click): wanted if it can act, else `selected`
// kept.
[[nodiscard]] int selectMember(const PartyTables& tables, const Party& party, int selected, int wanted);
// The selection kept valid: `selected` while it can act, else the next one after it who can (wrapping round); -1 when
// no one can.
[[nodiscard]] int keepSelection(const PartyTables& tables, const Party& party, int selected);

// --- Skills ---

enum class RankCheck : std::uint8_t { Ok, NotKnown, Top, ClassMax, LevelTooLow };
// Whether a trainer can teach `skill` its next rank: known, below grandmaster, within the class row's maximum, its
// level at the next rank's threshold.
[[nodiscard]] RankCheck canRaiseRank(const PartyTables& tables, const ClassRow& row, Skill skill, SkillLevel known);
// Gives the character `skill` at `rank`, its level at least the rank's (bin/game --skill, for play-tests: plan
// item-skill-ranks); no class rule checked.
void giveSkill(const PartyTables& tables, Character& c, Skill skill, Rank rank);

// Skill points (plan character-skills-page, MM7's rule): raising a skill from level N to N+1 costs N+1 points. No level
// cap: a rank caps only what a trainer teaches.
[[nodiscard]] constexpr int skillRaiseCost(int level) { return level + 1; }
enum class RaiseCheck : std::uint8_t { Ok, NotKnown, Points };
// Whether the character can raise `skill` now: known (level above 0) and skillRaiseCost's points to spend.
[[nodiscard]] RaiseCheck canRaiseSkill(const Character& c, Skill skill);
// Raises it a level and spends the points if canRaiseSkill allows it; what canRaiseSkill said.
RaiseCheck raiseSkill(Character& c, Skill skill);

// --- Creation ---

// The bonus points not yet spent: the pool minus every attribute's distance above its base (below it gives back).
[[nodiscard]] int pointsLeft(const ClassRow& row, const std::array<int, ATTRIBUTES>& attributes);
// What breaks the creation rule (empty: none): a name (plan party-create), a tier 1 class, each attribute within its
// range, no points overspent, STARTING_SKILLS picks from the class's list, each once, none of its fixed ones.
[[nodiscard]] std::vector<std::string> creationErrors(const PartyTables& tables, const CreationChoice& choice);
// The character of a choice that passes creationErrors: level 1, the fixed and picked skills at level 1, full health
// and mana, its homeland (homelandOf) and what that knows from birth (knowledge.tsv's start, plan
// knowledge-per-person).
[[nodiscard]] Character createCharacter(const PartyTables& tables, const CreationChoice& choice);
// The default party (party_default.tsv) and START_GOLD.
[[nodiscard]] Party defaultParty(const PartyTables& tables);
// The starting item of each skill the character knows (skills.tsv's start_item, plan skill-starting-items), one each:
// in the grid at the first free cell, never worn (the user 2026-12-16: the player equips them). The problems:
// an unknown item id, no room (`skills.tsv:LINE: start_item: ...`).
std::vector<std::string>
giveSkillItems(const Tables& tables, const PartyTables& partyTables, const std::string& mediaDir, Character& c);
// Gives every member the skills' items (giveSkillItems), then the default party's starting items (party_default.tsv's
// items, plan inventory-screen: a place's extras) in the grids, each at its first free cell (its cells from its
// picture under `mediaDir`), and the main line's opening (plan invitation-letter): each quest with no giver is given,
// its bring goal's items (the duke's letter) in the first member's grid, else the next one's with room. An unknown
// item or one without room is an error (`<tablesDir>/party_default.tsv:7: items: ...`).
void giveStartingItems(
	const Tables& tables,
	const PartyTables& partyTables,
	const std::string& tablesDir,
	const std::string& mediaDir,
	Party& party,
	std::vector<std::string>& errors
);
// Whether some member carries the item (its id) in the grid or on the doll: a key (plan map-movers).
[[nodiscard]] bool carries(const Party& party, std::string_view item);
// Takes every one of the item out of the grids and off the dolls (bin/game --without: a play-test without a key).
void takeAway(Party& party, std::string_view item);
// Puts one `item` as found (its grid `cells`) into the grid of member `selected`, else of the next one after it with
// room, in turn (plans foraging, village-quests): who got it; -1 when no grid had room.
int putInGrids(const Tables& tables, Party& party, int selected, const ItemRow& item, ItemCells cells);
int putInGrids(Party& party, int selected, const Item& item, ItemCells cells); // the item as it is (plan monster-loot)

// --- Equipping ---

enum class EquipCheck : std::uint8_t { Ok, NotWorn, WrongSlot, SkillMissing, RankTooLow, SlotTaken };
// Whether `item` goes on the doll at `position`: a worn item, its slot that position's, its skill known at the item's
// rank or above (plan item-skill-ranks), every slot it covers free (a two-handed weapon takes the off hand too, but not
// a spear master's spear). A second weapon goes to the off hand by its skill's rank (offHandWeapon, weapon_ranks.h).
[[nodiscard]] EquipCheck canEquip(const Tables& tables, const Character& c, const ItemRow& item, int position);
// Puts it on if canEquip allows it (for its row).
EquipCheck equip(const Tables& tables, Character& c, const Item& item, int position);
// The position of the item covering `position` (itself, or the main hand for a two-handed weapon's off hand); -1:
// free.
[[nodiscard]] int coveredBy(const Tables& tables, const Character& c, int position);
// Takes off the item covering `position`: empty when there is none.
Item unequip(const Tables& tables, Character& c, int position);
// The doll positions of the worn items in the way of `item` at `position` (plan inventory-ux, the swap): what covers
// the position and every slot the item covers (a two-handed weapon over a sword and a shield: both; a shield over a
// two-handed weapon: the weapon). Empty when nothing is.
[[nodiscard]] std::vector<int> inTheWay(const Tables& tables, const Character& c, const ItemRow& item, int position);

// --- Drinking (plan inventory-ux) ---

// The character drinks a potion: its effect (the potions table's effect and amount, plus 1 per `per_power` of the
// potion's power: plan alchemy-base): heal restores health up to healthMax, mana mana up to manaMax, cure_poison
// clears poisoned, poison sets it (at `now`, game minutes); might and
// resist, attack, damage, armour, regen and regen_mana are buffs (plan alchemy-elements): potionBuffs', the same potion
// drunk again renews it. An unidentified potion works the same (MM's way). Drunk even when it does nothing now (full
// health). The message line's text ("Egle drinks the Healing potion", then its row's `says`: ": it tastes of nothing");
// the caller uses the item up. Refused (the text says why, `drank` false): not a potion, or the character is dead.
struct Drink {
	bool drank = false;
	std::string text;
};
[[nodiscard]] Drink drink(const Tables& tables, Character& c, const Item& item, double now);
// The member uses an item with a `use` up (plan map-items): food goes to the party's store, with no upper limit (past a
// tavern's fill too), skill points to the member. The message line's text ("Egle eats the Apple: 6 days of food",
// "Darius feels lucky: 2 skill points"); the caller uses the item up. Refused as a drink is: nothing to use, or dead.
struct Use {
	bool used = false;
	std::string text;
};
[[nodiscard]] Use useItem(Party& party, int member, const ItemRow& item);
// The info box's line of it: "Use: 1 day of food for the party"; empty: it has none.
[[nodiscard]] std::string useText(const ItemRow& item);
// What a potion's effect amounts to at its power: the row's amount, + 1 per `per_power` of it.
[[nodiscard]] int potionAmount(const ItemRow& row, int power);
// The buffs a timed potion (might, resist, attack, damage, armour; plans alchemy-elements, alchemy-master) of `power`
// gives at `now`, two when it raises two resistances: POTION_MINUTES_PER_POWER
// game minutes a power (at least one power's: a Potion of might of an old save has none); none for another potion.
// The regen and regen_mana ones (plan alchemy-grey; the ticks: regenerate, afflictions.h) are shorter, one tick a
// power.
constexpr int POTION_MINUTES_PER_POWER = 30;
constexpr int REGEN_POTION_MINUTES_PER_POWER = 10;
[[nodiscard]] std::vector<Buff> potionBuffs(const ItemRow& row, int power, double now);

// A skill's power (plan alchemy-base; MM7's): its level times its rank's factor, normal 1, expert 2, master 3,
// grandmaster 5; 0 when not known. A brewed potion's power comes of it (brewPower, alchemy.h).
[[nodiscard]] constexpr int rankFactor(Rank rank) {
	constexpr std::array<int, RANKS> FACTORS = {1, 2, 3, 5};
	return FACTORS[static_cast<size_t>(rank)];
}
[[nodiscard]] constexpr int skillPower(SkillLevel known) {
	return known.level < 1 ? 0 : known.level * rankFactor(known.rank);
}

// --- Repairing (plan repair-skill) ---

// The Repair power of a skill: as identifyPower (its level times its rank's factor; grandmaster mends anything).
[[nodiscard]] int repairPower(SkillLevel known);
enum class RepairCheck : std::uint8_t { Ok, NotBroken, NoSkill, TooHard };
// Whether `c` can mend the item: broken, its Repair power at the item's repairDifficulty (item.h) or above.
[[nodiscard]] RepairCheck canRepair(const Tables& tables, const Character& c, const Item& item);
// The party's best repairer for the item: the conscious member with the most Repair power; -1 when none is conscious.
[[nodiscard]] int bestRepairer(const Party& party);
// The best repairer mends it if they can; the message line's text: "Egle mends the Spear", "Nobody in the party has
// the Repair skill", "The Spear needs Repair 4: best is Egle with 2"; empty when it is not broken.
std::string repairByParty(const Tables& tables, const PartyTables& partyTables, Party& party, Item& item);

// --- Identifying (plan unidentified-items) ---

// The Identify item power of a skill: its level times its rank's factor (normal 1, expert 2, master 3), MM's;
// grandmaster identifies anything. 0 when not known.
[[nodiscard]] int identifyPower(SkillLevel known);

enum class IdentifyCheck : std::uint8_t { Ok, Known, NoSkill, TooHard };
// Whether the character can identify the item: unidentified, its Identify item power at the item's difficulty
// (identifyDifficulty, item.h) or above.
[[nodiscard]] IdentifyCheck canIdentify(const Tables& tables, const Character& c, const Item& item);
// Identifies it if canIdentify allows it.
IdentifyCheck identify(const Tables& tables, Character& c, Item& item);
// The message line's text: "Egle identifies the Gem ring of Might", "Darius has no Identify item skill", "Egle cannot
// identify the Unknown potion" (never what it takes: plan identify-no-hint); empty for Known.
[[nodiscard]] std::string identifyText(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& item,
	IdentifyCheck check
);

// The party as text: per character the class, attributes, health, mana, skills, condition (bin/game --party-dump).
[[nodiscard]] std::string partyDump(const PartyTables& tables, const Party& party);

#endif
