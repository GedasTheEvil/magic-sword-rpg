#ifndef CHARACTER_STATS_H
#define CHARACTER_STATS_H

#include "character.h"
#include "party_names.h"
#include "../core/rgb.h"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// A character's numbers as the Stats page shows them (plan character-stats-page, design.md Party), GL-free: current /
// base (the worn, identified items' enchantments on top of the base), armour class, attack and damage (MM7's formulas,
// provisional until the combat plan), the experience a level needs. Each a pure function of the tables and the
// character; tests/unit/character_stats_test.cpp checks them.

// --- The gear bonus ---

// One worn item's part of a gear bonus: its name (itemName) and its amount.
struct GearPart {
	std::string item;
	int amount = 0;
};
// The worn (doll) items whose magic works (identified: activeEnchantment, item.h) and carry `effect`, by doll position.
[[nodiscard]] std::vector<GearPart> gearParts(const Tables& tables, const Character& c, Effect effect);
// Their amounts' sum: what the gear adds to `effect`.
[[nodiscard]] int gearBonus(const Tables& tables, const Character& c, Effect effect);

[[nodiscard]] constexpr Effect attributeEffect(Attribute a) { return static_cast<Effect>(a); }
[[nodiscard]] constexpr Effect resistanceEffect(Resistance r) {
	return static_cast<Effect>(static_cast<int>(Effect::ResistFire) + static_cast<int>(r));
}

// The base plus the gear: an attribute, a resistance.
[[nodiscard]] int currentAttribute(const Tables& tables, const Character& c, Attribute a);
[[nodiscard]] int currentResistance(const Tables& tables, const Character& c, Resistance r);

// Sets healthMax and manaMax with the gear (MM's): from the current endurance and casting attributes, plus the worn
// items' hit_points and spell_points; health and mana are clamped to them (an item came off).
void updateMaxima(const Tables& tables, const PartyTables& partyTables, Character& c);

// --- Armour class, attack, damage ---

// Armour class, its parts: the worn items' armour values, their `armour` enchantments, the speed's bonus, and each
// worn piece's armour skill (light, medium, heavy, shield: armourSkillBonus, weapon_ranks.h) and what the rank of
// the weapon in hand's guards (staff, sword, spear: weaponRanks).
// With the gear, Stone Skin's too (plan magic-normal-spells).
struct ArmourClass {
	int items = 0, enchantments = 0, speed = 0, skills = 0, spells = 0;
	int weapon = 0; // the weapon skill's rank (plan weapon-armour-ranks)
	[[nodiscard]] int total() const {
		return std::max(0, items + enchantments + speed + skills + spells + weapon);
	} // never below 0
};
// With `gear` the current one; without, the base: no enchantment and the base speed's bonus.
[[nodiscard]] ArmourClass
armourClass(const Tables& tables, const PartyTables& partyTables, const Character& c, bool gear = true);

// An attack (melee or a bow's shot), its parts and its damage range.
struct Attack {
	bool possible = false; // false: no bow (the page shows N/A)
	// The weapon's attack bonus (on the damage too, plan sword-types), the current accuracy's bonus, its skill level.
	int weapon = 0, accuracy = 0, skill = 0;
	int spells = 0; // Bless's (plan magic-normal-spells) or a potion's
	int spellDamage = 0; // a potion's on the damage (plan alchemy-master)
	int armsmaster = 0, armsDamage = 0; // Armsmaster's attack and damage bonus, melee only (plan armsmaster-melee)
	int rankDamage = 0; // the weapon skill's rank on the damage (weaponRanks, plan weapon-armour-ranks)
	int rankSpeed = 0; // ...in speed points off the recovery
	int pierce = 0; // ...the percent of the target's armour class that does not count
	int arrows = 1; // ...a shot's
	int stun = 0; // ...the percent of the hits that stun (plan monster-conditions)...
	bool holds = false; // ...or hold
	int might = 0; // melee only: the current might's bonus on the damage
	int damageMin = 0, damageMax = 0; // at least 1
	// What the damage has on top of the dice.
	[[nodiscard]] int damageBonus() const { return weapon + might + armsDamage + spellDamage + rankDamage; }
	[[nodiscard]] int bonus() const { return weapon + accuracy + skill + spells + armsmaster; }
};
// Melee: the main-hand weapon's (and an off-hand weapon's dice and attack bonus too); the fist (1 to 3) without one.
[[nodiscard]] Attack meleeAttack(const Tables& tables, const PartyTables& partyTables, const Character& c);
// The ranged weapon's (bow, crossbow): its dice and attack bonus, no might (MM7's).
[[nodiscard]] Attack rangedAttack(const Tables& tables, const PartyTables& partyTables, const Character& c);

// --- Experience ---

// The experience a character needs to train to `level` at a hall (MM's: 1000 for level 2, then 2000 more, 3000
// more...).
[[nodiscard]] std::int64_t experienceFor(int level);
// Whether it has enough to train its next level.
[[nodiscard]] bool canTrain(const Character& c);

// --- The Stats page's rows ---

// Every row the page shows, by panel: the attributes; health, mana, armour class; condition, quick spell, homeland;
// age, level,
// experience;
// attack, damage, shoot, damage; the resistances.
enum class StatRow : std::uint8_t {
	Might,
	Intellect,
	Personality,
	Endurance,
	Accuracy,
	Speed,
	Health,
	Mana,
	ArmourClass,
	Condition,
	QuickSpell, // plan magic-normal-spells: the spell Z casts
	Homeland, // plan class-homelands
	Reputation, // plan reputation: the party's, with whose land it is in
	Age,
	Level,
	Experience,
	Attack,
	Damage,
	Shoot,
	ShootDamage,
	Fire,
	Air,
	Water,
	Earth,
	Poison,
	Body,
	Mind, // the flat ones (plan light-path-resistances): on the page only for a character who has them
	Spirit,
	Dark
};
constexpr int STAT_ROWS = static_cast<int>(StatRow::Dark) + 1;
constexpr StatRow FIRST_FLAT = StatRow::Mind;
// Whether the character has flat resistances (the Light third tier's: ClassRow::flatResist).
[[nodiscard]] bool hasFlatResistance(const Character& c);

// How the row's current number shows: green above the base (or experience enough to train), red below, plain.
enum class StatTone : std::uint8_t { Plain, Up, Down };
struct StatLine {
	std::string label; // "Might", "Armour class", "Condition:"
	std::string value; // "25", "38", "+7", "3 - 8", "N/A", "Good"
	std::string base; // after a "/": "22"; empty: none
	StatTone tone = StatTone::Plain;
	std::optional<Rgb> colour; // the condition's colour (conditions.tsv), over the tone
};
[[nodiscard]] StatLine statLine(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	StatRow row,
	const std::string& reputation = {}
);
// Its info box (plan right-click-info): what the number does and where it comes from ("Might 25 / 22: +3 from the
// Gem ring of Might"), the attribute's bonus, the parts of a sum.
[[nodiscard]] std::string statInfo(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	StatRow row,
	const std::string& reputation = {}
);

#endif
