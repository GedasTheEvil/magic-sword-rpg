#include "scrolls.h"
#include "combat.h"
#include "reading.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include <algorithm>
#include <format>

namespace {

auto findItem(const Character& c, std::string_view id) {
	return std::ranges::find_if(c.inventory.items(), [id](const PlacedItem& p) { return p.item.id == id; });
}

} // namespace

SkillLevel scrollSkill(const ItemRow& scroll) { return {scroll.castLevel, scroll.castRank}; }

bool hasItem(const Character& c, std::string_view id) { return findItem(c, id) != c.inventory.items().end(); }

bool useUp(Character& c, std::string_view id) {
	const auto it = findItem(c, id);
	return it != c.inventory.items().end() && c.inventory.take(it->x, it->y).has_value();
}

CastCheck canCastScroll(const PartyTables& partyTables, const Character& c, const ItemRow& scroll, bool recovering) {
	if (!hasItem(c, scroll.id))
		return CastCheck::NoScroll;
	if (!ableToFight(partyTables, c))
		return CastCheck::CannotAct;
	if (c.conditions.test(static_cast<size_t>(Condition::Insane)))
		return CastCheck::Insane;
	if (canRead(c, scroll) != ReadCheck::Ok)
		return CastCheck::CannotRead;
	return recovering ? CastCheck::Recovering : CastCheck::Ok;
}

std::string scrollRefusal(
	const PartyTables& partyTables,
	const Character& c,
	const ItemRow& scroll,
	const SpellRow& spell,
	CastCheck check
) {
	if (check == CastCheck::CannotRead)
		return readRefusal(partyTables, c, scroll, canRead(c, scroll));
	if (check == CastCheck::NoScroll)
		return std::format("{} has no {} any more", c.name, scroll.name);
	return castRefusal(c, spell, check);
}
