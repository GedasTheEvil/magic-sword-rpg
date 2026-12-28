#include "party.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/training.h"
#include "../../src/world/item_row.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <vector>

namespace {

// The better of two pieces for the same place: more armour, or more damage a second.
double worth(const ItemRow& item) { return item.damage.count > 0 ? mean(item.damage) / item.recovery : item.armour; }

// Puts on, place by place, the best piece worth at most `gold` (a one-handed weapon for who can carry a shield).
void wearBest(const Tables& tables, Character& c, int gold) {
	const bool shield = c.baseSkill(Skill::Shield).level > 0;
	for (int position = 0; position < static_cast<int>(Slot::Ring); position++) {
		const ItemRow* best = nullptr;
		for (const ItemRow& item : tables.items) {
			if (item.value > gold || item.treasure == 0 || (item.damage.count == 0 && item.armour == 0) ||
				item.rank != Rank::Normal || (shield && item.twoHanded) ||
				(slotOf(position) == Slot::OffHand && item.armour == 0) ||
				canEquip(tables, c, item, position) != EquipCheck::Ok)
				continue;
			if (best == nullptr || worth(item) > worth(*best))
				best = &item;
		}
		if (best != nullptr) {
			Item item;
			item.id = best->id;
			equip(tables, c, item, position);
		}
	}
}

// Skill points from level 2 on, spent on the skills in turn while one can be raised.
void spendPoints(Character& c, const std::vector<Skill>& on) {
	c.skillPoints += skillPointsBy(c.level);
	for (bool raised = true; raised;) {
		raised = false;
		// The lowest first, so that the points spread.
		const auto next = std::ranges::min_element(on, {}, [&](Skill s) { return c.baseSkill(s).level; });
		if (next != on.end())
			raised = raiseSkill(c, *next) == RaiseCheck::Ok;
	}
}

} // namespace

Party partyAt(const Tables& tables, const PartyTables& partyTables, int level, int gear) {
	Party party = defaultParty(partyTables);
	for (Character& c : party.members) {
		c.level = level;
		wearBest(tables, c, gear * level);
		std::vector<Skill> used; // the skills of what it wears
		for (const Item& item : c.doll)
			if (const ItemRow* row = tables.item(item.id);
				row != nullptr && c.baseSkill(row->skill).level > 0 && !std::ranges::contains(used, row->skill))
				used.push_back(row->skill);
		if (c.baseSkill(Skill::Bodybuilding).level > 0)
			used.push_back(Skill::Bodybuilding);
		spendPoints(c, used);
		updateMaxima(tables, partyTables, c);
		c.health = c.healthMax;
		c.mana = c.manaMax;
	}
	return party;
}
