#ifndef MAGIC_H
#define MAGIC_H

#include "character.h"
#include "party_names.h"
#include "../core/rgb.h"
#include "../core/rng.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Magic (plan magic-normal-spells, design.md Magic), GL-free: learning a spell from a book or a rune stone, whether a
// character can cast one, its numbers by the caster's skill (rolled per level, MM's), and the spells that work on the
// party alone (buffs, heals, cures). The spells that touch monsters (bolts, Sparks, Tremor, Turn Undead) are
// FightState's (fight_state.h), on these numbers. tests/unit/magic_test.cpp.

// A school's colour: its missiles' glow and light (as its icons', tools/textures/spells.py).
[[nodiscard]] Rgb spellColour(Skill school);
// A flying spell's, by what it deals: its school's; poison green (a monster's, plan monster-spells).
[[nodiscard]] Rgb damageColour(DamageType type);
// The caster's skill in a spell's school (level 0: not known).
[[nodiscard]] SkillLevel schoolSkill(const Character& c, Skill school);
[[nodiscard]] bool knowsSpell(const Character& c, std::string_view spell);

// --- Learning ---

enum class SpellLearnCheck : std::uint8_t { Ok, NotASpell, Known, Dead, NoSkill, RankTooLow, CannotRead };
// Whether the character can learn the spell `item` teaches: not dead, the school known at the spell's rank or above,
// not known yet, the item read by the learner (canRead, reading.h: plan letters-runes).
[[nodiscard]] SpellLearnCheck canLearn(const Tables& tables, const Character& c, const ItemRow& item);
struct Learn {
	bool learned = false; // the item is used up
	std::string text; // the message line: "Egle learns Fire Bolt", or why not
};
// Learns it if canLearn allows it (read from the inventory: the item dropped on the paper doll).
[[nodiscard]] Learn learnSpell(const Tables& tables, const PartyTables& partyTables, Character& c, const ItemRow& item);
// The spell of its school's cheapest normal-rank spell (the first in the table on a tie): a new caster's first.
[[nodiscard]] const SpellRow* firstSpell(const Tables& tables, Skill school);
// The item that teaches `spell`: a rune stone where one does, else a book (design.md open question 1); null: none.
// With a reader (plan letters-runes): the first of those `reader` can read (canRead); null: none it reads.
[[nodiscard]] const ItemRow* teacherOf(const Tables& tables, std::string_view spell, const Character* reader = nullptr);

// --- Casting ---

// CannotRead, NoScroll: a scroll's alone (canCastScroll, scrolls.h: plan spell-scrolls).
enum class CastCheck : std::uint8_t { Ok, NotKnown, CannotAct, Insane, Mana, Recovering, CannotRead, NoScroll };
// Whether `c` can cast `spell` now: known, able to act (not unconscious, dead, stoned, paralysed), the mana, not
// recovering.
[[nodiscard]] CastCheck
canCast(const PartyTables& partyTables, const Character& c, const SpellRow& spell, bool recovering);
// The message line's why ("Egle has too little mana for Fire Bolt"); empty for Ok.
[[nodiscard]] std::string castRefusal(const Character& c, const SpellRow& spell, CastCheck check);

// The spell's whole-party reach at the caster's rank: a party spell, or a character one from its party_from rank.
[[nodiscard]] bool wholeParty(const SpellRow& spell, Rank rank);
// The amount at `known`'s rank: base + perLevel once per level, + percent of `healthMax`; 0 where it has none.
[[nodiscard]] int rollAmount(const SpellAmount& amount, int level, int healthMax, Rng& rng);
[[nodiscard]] int rollAmount(const SpellRow& spell, SkillLevel known, int healthMax, Rng& rng);
// Its least and greatest (the spellbook's info box).
[[nodiscard]] std::pair<int, int> amountRange(const SpellAmount& amount, int level);
// Game minutes it lasts at `known`; 0: it does not last.
[[nodiscard]] double lengthMinutes(const SpellRow& spell, SkillLevel known);
// What a slowing spell divides a monster's speed by (plan monster-conditions): an Afflict's size, a damage spell's
// SLOW_DIVISOR; 1 for a spell that does not slow.
constexpr float SLOW_DIVISOR = 2.f;
[[nodiscard]] float slowDivisor(const SpellRow& spell, Rank rank);
// Seconds the caster waits after it: `rank`'s recovery less the speed bonus, as a weapon's (combat.h).
[[nodiscard]] float spellRecovery(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const SpellRow& spell,
	Rank rank
);

// A cast on the party (target party, character or the light's none): `caster` spends nothing here (the fight's cast
// spends the mana and starts the recovery); `target` the character a character spell is cast on (ignored when the
// spell takes the whole party). Buffs last from `now` (game minutes). `skill`: what it is cast at, a scroll's (plan
// spell-scrolls); none: the caster's. The message line's text.
struct PartyCast {
	bool worked = true; // false: a cure that found nothing to cure in time (the mana is spent all the same)
	std::string text;
};
// Why `spell` does nothing for the character it is cast on, known before the mana is spent (plan magic-expert-effects):
// no weapon for a coat, a soul already gone; empty: cast it.
// Plan magic-master-self: one who is not dead, or dead too long, for a Raise at `known`, `now` minutes; too little
// health for a Share.
[[nodiscard]] std::string targetRefusal(
	const Tables& tables,
	const Party& party,
	const SpellRow& spell,
	int target,
	SkillLevel known,
	double now
);
// Plan magic-master-self: `pot` health dealt out evenly, no share past its `room`; what does not go round falls to the
// first, a point each.
[[nodiscard]] std::vector<int> evenShares(int pot, const std::vector<int>& room);
[[nodiscard]] PartyCast castOnParty(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int caster,
	int target,
	const SpellRow& spell,
	double now,
	Rng& rng,
	std::optional<SkillLevel> skill = std::nullopt
);

// The spellbook's info box (MM6's): left the picture, the school, the mana; right the name, what it does and a line
// per rank with its numbers ("Normal: 4 + 1 a level damage").
struct SpellInfoBox {
	std::string name, school, mana, text;
	std::array<std::string, RANKS> ranks;
};
[[nodiscard]] SpellInfoBox spellInfoBox(const PartyTables& partyTables, const SpellRow& spell);
// Whether the quick key asks before it casts: where to (Way Home), whom (Call Back, never its caster).
[[nodiscard]] bool quickAsks(const SpellRow& spell);
// Who casts the quick spell (Z, as Q attacks; plan exploration-topics): the selected one if it is ready (able to act,
// not recovering), else the first ready one in party order; -1: none.
[[nodiscard]] int quickCaster(int selected, const std::array<bool, PARTY_SIZE>& ready);
// The schools the character knows (magic skills above level 0), in skill order: the spellbook's tabs.
[[nodiscard]] std::vector<Skill> knownSchools(const PartyTables& partyTables, const Character& c);
// The spellbook's slots of `school`: its spells in the table's order (at most SPELLBOOK_SLOTS), known or not.
[[nodiscard]] std::vector<const SpellRow*> schoolSpells(const Tables& tables, Skill school);

#endif
