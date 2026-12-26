#ifndef TRAP_ROW_H
#define TRAP_ROW_H

#include "rule_names.h"
#include "tsv.h"
#include <optional>
#include <string>

// A row of traps.tsv (plan traps-secret-doors, design.md Maps; tables.h loads it).

struct TrapRow {
	std::string id, name;
	std::string inChest; // the hint's words of it on a chest: "a poisoned needle in the lock"
	DamageType type = DamageType::Physical;
	Dice damage; // rolled for each it hits
	bool party = false; // it hits everybody, not only who opens the chest
	std::optional<Condition> condition; // what a hit leaves
	int line = 0;
};

#endif
