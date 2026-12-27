#ifndef DAMAGE_H
#define DAMAGE_H

#include "character.h"
#include "party_names.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include <array>
#include <cstddef>
#include <optional>

// Damage types and the damage that reaches a character (plan fight-damage-paths, design.md Combat), GL-free: one table
// from a damage type to the magic school whose spells deal it and to the character resistance that cuts it, and one
// entry for every hit on a character (a monster's bite or missile; later monster spells and traps).
// tests/unit/damage_test.cpp.

// A damage type's row: the school whose spells deal it (Skill::None: no school's) and the character resistance
// against it (none: a character has none but the Light path's flat percentages, Character::flatResist).
struct DamageKind {
	DamageType type = DamageType::Physical;
	Skill school = Skill::None;
	std::optional<Resistance> resistance;
};
// By DamageType.
constexpr std::array<DamageKind, DAMAGE_TYPES> DAMAGE_KINDS = {{
	{DamageType::Physical, Skill::None, std::nullopt},
	{DamageType::Fire, Skill::Fire, Resistance::Fire},
	{DamageType::Air, Skill::Air, Resistance::Air},
	{DamageType::Water, Skill::Water, Resistance::Water},
	{DamageType::Earth, Skill::Earth, Resistance::Earth},
	{DamageType::Poison, Skill::None, Resistance::Poison},
	{DamageType::Body, Skill::Body, Resistance::Body},
	{DamageType::Mind, Skill::Mind, std::nullopt},
	{DamageType::Spirit, Skill::Spirit, std::nullopt},
	{DamageType::Light, Skill::Light, std::nullopt},
	{DamageType::Dark, Skill::Dark, std::nullopt},
}};

// The damage a school's spells do (a monster resists it: monster-resistances); physical for a skill that is no school.
[[nodiscard]] constexpr DamageType schoolDamage(Skill school) {
	for (const DamageKind& k : DAMAGE_KINDS)
		if (k.school == school && school != Skill::None)
			return k.type;
	return DamageType::Physical;
}
// The school whose Resist spell adds to the resistance (Fire Resistance to fire); Skill::None: none (poison).
[[nodiscard]] constexpr Skill resistanceSchool(Resistance r) {
	for (const DamageKind& k : DAMAGE_KINDS)
		if (k.resistance == r)
			return k.school;
	return Skill::None;
}

// The character's current resistance to the damage type (currentResistance, character_stats.h); for mind, spirit
// and dark its class's flat percentage (plan light-path-resistances); for physical
// what the worn body armour's rank cuts (physicalCut, weapon_ranks.h); 0 for a type it has none against.
[[nodiscard]] int characterResistance(const Tables& tables, const Character& c, DamageType type);
// The one way damage reaches a character: the amount less its resistance to the type, as a monster's (combat.h
// resistedDamage: the points are the percent ignored, always, no roll), taken off its health with
// its conditions updated (unconscious, dead). Returns the damage taken.
int damageCharacter(const Tables& tables, Character& c, DamageType type, int amount);
// Percent off a monster's missile before the resistance: a grandmaster's shield (missileCut, weapon_ranks.h) or Wind
// Wall (plan magic-expert-effects), the larger, never both.
[[nodiscard]] int missileShare(const Tables& tables, const Character& c);

#endif
