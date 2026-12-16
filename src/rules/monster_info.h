#ifndef MONSTER_INFO_H
#define MONSTER_INFO_H

// What the monster info screen shows (plan monster-info, design.md Combat): a monster's name, health, effects, its
// numbers from its monsters.tsv row and its resistances, as text. GL-free; drawn by src/game/monster_info_view.*,
// laid out by ui::monsterInfoLayout (src/core/dialog_layout.h), tested by tests/unit/monster_info_test.cpp.
// Every value shows for now; plan identify-monster hides what the party does not know.

#include "../world/tables.h"
#include <string>
#include <vector>

struct MonsterInfoLine {
	std::string label, value;
};

struct MonsterInfo {
	std::string name;
	int health = 0, healthMax = 1;
	bool healthKnown = true; // false: the bar stays empty and the hit points show "? / max" (no See Life)
	std::vector<std::string> effects; // its conditions ("Dead", "Afraid"); empty: "None" shows
	std::vector<MonsterInfoLine> numbers; // hit points (now / max), armour class, attack, damage, spell
	std::vector<MonsterInfoLine> resistances; // one per damage type, physical last (MM8's order: the schools first)
};

// What the screen knows of a monster: its row, the name it goes by (a villager's own), its live health and effects.
[[nodiscard]] MonsterInfo
monsterInfo(const MonsterRow& row, const std::string& name, int health, std::vector<std::string> effects);
// Without See Life (plan magic-normal-spells) the health left is not known: hides it.
void hideHealth(MonsterInfo& info);
// A resistance as the screen writes it: "0", "50 %", "Immune".
[[nodiscard]] std::string resistanceText(int percent);
// The damage types in the screen's order: the magic's, poison, then physical.
[[nodiscard]] const std::vector<DamageType>& resistanceOrder();

#endif
