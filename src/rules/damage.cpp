#include "damage.h"
#include "character_stats.h"
#include "combat.h"
#include "weapon_ranks.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include <algorithm>

namespace {

constexpr bool rowsInOrder() {
	for (size_t i = 0; i < DAMAGE_KINDS.size(); i++)
		if (static_cast<size_t>(DAMAGE_KINDS[i].type) != i)
			return false;
	return true;
}
static_assert(rowsInOrder(), "DAMAGE_KINDS follows DamageType's order");

} // namespace

int characterResistance(const Tables& tables, const Character& c, DamageType type) {
	if (type == DamageType::Physical)
		return physicalCut(tables, c); // plan weapon-armour-ranks
	const std::optional<Resistance> r = DAMAGE_KINDS[static_cast<size_t>(type)].resistance;
	return r ? currentResistance(tables, c, *r) : c.flatResist[static_cast<size_t>(type)];
}

int damageCharacter(const Tables& tables, Character& c, DamageType type, int amount) {
	const int taken = resistedDamage(amount, characterResistance(tables, c, type));
	loseHealth(c, taken);
	return taken;
}

int missileShare(const Tables& tables, const Character& c) {
	return std::max(missileCut(tables, c), buffAmount(c, SpellEffect::MissileGuard));
}
