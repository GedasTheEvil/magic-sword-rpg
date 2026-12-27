#ifndef WEAPON_OILS_H
#define WEAPON_OILS_H

#include "character.h"
#include "item.h"
#include "../world/tables_fwd.h"
#include <string>
#include <vector>

// Weapon oils (plan weapon-oils, design.md Alchemy), GL-free: an oil (potions.tsv's `coat`, brewed of an essence and
// a dark potion) held and dropped on a weapon, in the grid or worn, coats it (Item::coat): every hit with it, a shot
// too, does extra damage of the coat's type (rollEnchantmentDamage, combat.h), until a game time. A draining one
// (plan alchemy-elements, potions.tsv's `coat_drain`: the Wasting oil) adds nothing to the hit: it starts a drain on
// the monster (Monster::startWasting). The timer is the buffs' (game minutes, ended by the world's update).
// tests/unit/weapon_oils_test.cpp.

// Whether `held` is an oil and `target` a weapon: the drop oils it (dropTarget, character_screen.h).
[[nodiscard]] bool oils(const ItemRow& held, const ItemRow& target);
// The coat an oil of `power` gives at `now` (game minutes): its row's damage + 1 per coat_per_power of the power, for
// COAT_MINUTES + COAT_MINUTES_PER_POWER a point of it.
constexpr int COAT_MINUTES = 60, COAT_MINUTES_PER_POWER = 10;
[[nodiscard]] Coat coatOf(const ItemRow& oil, int power, double now);

// `who` rubs the oil into the weapon: its coat replaced. The message line's text ("Darius coats the Sword with the
// Poison oil"), why refused (`done` false, nothing changed): `who` is not conscious, the weapon is broken. The caller
// uses the oil up.
struct Coating {
	bool done = false;
	std::string text;
};
Coating coatWeapon(const Tables& tables, const Character& who, Item& weapon, const Item& oil, double now);

// Hardening (plan alchemy-master): the Tempering oil (potions.tsv's effect `harden`) dropped on a weapon, a piece of
// armour, a ring or an amulet, as an oil is: Item::hardened for good, it breaks far less often (breakWorn, combat.h).
[[nodiscard]] bool hardens(const ItemRow& held, const ItemRow& target);
// Refused, nothing changed: `who` is not conscious, the item is broken or hardened already. The caller uses the oil up.
Coating hardenItem(const Tables& tables, const Character& who, Item& item, const Item& oil);

// Ends every coat whose time is up at `now`, on the dolls and in the grids; a line each for the message line ("The
// poison on Darius's Sword wears off").
std::vector<std::string> expireCoats(const Tables& tables, Party& party, double now);

// The info box's lines: an oil's ("Coats a weapon: poison damage +4 for 2 h 40 min"), a coated weapon's ("Coated:
// poison damage +4, 1 h 5 min left"; `now` below 0, no clock: without the time left).
// A timed potion's line (potionBuffs, plan alchemy-elements): "Fire resistance +7 for 4 h", "Fire and water resistance
// +7 for 4 h", "Attack +7 for 4 h", "+3 health every 10 minutes for 3 h 20 min" (plan alchemy-grey); empty for another.
[[nodiscard]] std::string potionText(const ItemRow& potion, int power);
[[nodiscard]] std::string oilText(const ItemRow& oil, int power);
[[nodiscard]] std::string coatText(const Coat& coat, double now);

#endif
