#ifndef SPELL_ROW_H
#define SPELL_ROW_H

#include "rule_names.h"
#include "tsv.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>

// A row of spells.tsv (plan magic-normal-spells, design.md Magic; tables.h loads it).

// Whom a spell is cast on: one monster (aimed as an attack), the whole party, one character (a portrait's click), or
// none (it works round the party: Sparks, Tremor, Turn Undead).
enum class SpellTarget : std::uint8_t { Monster, Party, Character, None };
constexpr std::array<const char*, 4> SPELL_TARGET_NAMES = {"monster", "party", "character", "none"};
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

#endif
