#ifndef MONSTER_INFO_H
#define MONSTER_INFO_H

// What the monster info screen shows (plan monster-info, design.md Combat): a monster's name, health, effects, its
// numbers from its monsters.tsv row and its resistances, as text. GL-free; drawn by src/game/monster_info_view.*,
// laid out by ui::monsterInfoLayout (src/core/dialog_layout.h), tested by tests/unit/monster_info_test.cpp.
// What the active character does not know shows "?" (plan identify-monster, hideUnknown).

#include "character.h"
#include "../world/monster_hours.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include <optional>
#include <string>
#include <vector>

struct MonsterInfoLine {
	std::string label, value;
};

struct MonsterInfo {
	std::string name;
	std::string mark; // on its picture's corner: "Bounty" (plan monthly-bounties); empty: none
	int health = 0, healthMax = 1;
	bool healthKnown = true; // false: the bar stays empty and the hit points show "? / max" (no See Life)
	bool effectsKnown = true; // false: no effects but Dead are told, "?" when none (plan identify-monster)
	std::vector<std::string> effects; // its conditions ("Dead", "Afraid"); empty: "None" shows
	std::vector<MonsterInfoLine> numbers; // hit points (now / max), armour class, attack, damage, spell
	std::vector<MonsterInfoLine> resistances; // one per damage type, physical last (MM8's order: the schools first)
};

// What the screen knows of a monster: its row, the name it goes by (a villager's own), its live health and effects. Its
// attack and damage are the hour's; when it is stronger or weaker has its own lines (plan monster-time-of-day).
[[nodiscard]] MonsterInfo monsterInfo(
	const MonsterRow& row,
	const std::string& name,
	int health,
	std::vector<std::string> effects,
	const MonsterHour& hour
);
// Without See Life (plan magic-normal-spells) the health left is not known: hides it.
void hideHealth(MonsterInfo& info);
// What the active character's Identify monster rank tells (plan identify-monster, MM's; none: not known): nothing
// but the name and the health bar; normal the hit points and the armour class; expert the attack, the damage and
// the spell; master the resistances; grandmaster the effects too (or `effectsSeen`: See Life from expert). The rest
// shows "?"; Dead always shows.
void hideUnknown(MonsterInfo& info, std::optional<Rank> identify, bool effectsSeen);
// The active (selected) character's Identify monster rank (the user, 2026-12-21: theirs, not the party's best); none
// without the skill or with nobody selected.
[[nodiscard]] std::optional<Rank> identifyMonsterRank(const Party& party, int selected);
// The rank a number's line (its label) needs; none for a label it does not know.
[[nodiscard]] std::optional<Rank> rankToKnow(const std::string& label);
// A resistance as the screen writes it: "0", "50 %", "Immune".
[[nodiscard]] std::string resistanceText(int percent);
// The damage types in the screen's order: the magic's, poison, then physical.
[[nodiscard]] const std::vector<DamageType>& resistanceOrder();

#endif
