#ifndef WEAPON_RANKS_H
#define WEAPON_RANKS_H

#include "character.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"

// What the ranks of the twelve weapon and armour skills do (plan weapon-armour-ranks; the table: design.md Party,
// Skills). Each rank adds to the ones before; L below is the skill's level as the effects read it (Character::skill).
// Pure rules, GL-free: character_stats, combat, damage and character's equipping ask them; tests/unit/
// weapon_ranks_test.cpp.

// What a weapon skill's ranks add to a blow or shot with its weapon, beside the level on the attack.
struct WeaponRanks {
	int damage = 0;
	int armour = 0; // to the wielder's armour class
	int speed = 0; // speed points off the recovery (CombatTuning::SPEED_POINT each)
	int pierce = 0; // percent of the target's armour class that does not count
	int arrows = 1; // a shot
	// Plan monster-conditions: the percent of the hits that stun for STUN_SECONDS; `holds`: hold for HOLD_SECONDS
	// instead.
	int stun = 0;
	bool holds = false;
};
constexpr int STUN_MOST = 30; // percent, one a level up to this
constexpr float STUN_SECONDS = 2.f, HOLD_SECONDS = 5.f;
constexpr int PIERCE_PER_LEVEL = 2; // percent...
constexpr int PIERCE_MOST = 50; // ...up to this
[[nodiscard]] WeaponRanks weaponRanks(Skill skill, SkillLevel known);
// The armour class left of `armour` for a blow that pierces `percent` of it, rounded up.
[[nodiscard]] int piercedArmour(int armour, int percent);

// What an armour skill adds to the armour class with its piece worn: L, times 1.5 (rounded down) or 2 by rank.
[[nodiscard]] int armourSkillBonus(Skill skill, SkillLevel known);
// The percent off physical damage the worn body armour's skill gives (medium 33 at grandmaster, heavy 25 at master, 50
// at grandmaster); 0 without. A broken piece gives nothing, here and below.
[[nodiscard]] int physicalCut(const Tables& tables, const Character& c);
// The percent off a missile's damage a grandmaster's shield gives.
[[nodiscard]] int missileCut(const Tables& tables, const Character& c);
// What a grandmaster's light armour adds to the resistance: L to fire, air, water and earth, else 0.
[[nodiscard]] int armourResistance(const Tables& tables, const Character& c, Resistance r);

// Whether the character may hold the weapon in the off hand: a one-handed sword from master, a dagger from expert.
[[nodiscard]] bool offHandWeapon(const Character& c, const ItemRow& item);
// Whether the item takes the slot when the character wears it: its `covers`, less the off hand of a two-handed spear
// for a master of the spear.
[[nodiscard]] bool takesSlot(const Character& c, const ItemRow& item, Slot slot);

#endif
