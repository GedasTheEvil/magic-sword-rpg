#ifndef ITEM_H
#define ITEM_H

#include "../world/tables.h"
#include <string>
#include <string_view>

// An item the party has (plan unidentified-items, design.md Items), GL-free: its table row, the enchantment on it and
// whether it is identified. Small and plain, every field a value: a save game stores it as it is.
//
// An item is found unidentified when its row's `identify` column is above 0 (potions) or it carries an enchantment.
// Until identified it shows as "Unknown" and its type ("Unknown ring") and its magic does not work: activeEnchantment
// is the one gate every rule that applies an enchantment goes through (the combat plan). Its plain numbers (damage,
// armour) work: they are the base item's.
struct Item {
	std::string id; // its ItemRow
	std::string enchantment; // its EnchantmentRow; empty: none
	int amount = 0; // the enchantment's rolled bonus; a damage enchantment rolls its dice per hit instead (0)
	bool identified = true;
	// A potion's power (plan alchemy-base): its brewer's Alchemy power (skillPower, character.h); a bought or found
	// one its row's fixed `power`.
	int power = 0;

	[[nodiscard]] bool empty() const { return id.empty(); }
	[[nodiscard]] bool operator==(const Item&) const = default;
};

// The Identify item power it needs (identifyPower, character.h): the larger of its row's `identify` and its
// enchantment's lowest treasure level; 0 for a plain item, always known.
[[nodiscard]] int identifyDifficulty(const Tables& tables, const Item& item);
// The item as a shop sells it or a skill starts with it: known, a potion at its row's power.
[[nodiscard]] Item knownItem(const ItemRow& row);
// The item as found: identified when its difficulty is 0, a potion at its row's power.
[[nodiscard]] Item foundItem(const Tables& tables, std::string id, std::string enchantment = {}, int amount = 0);

// Its enchantment while it works: none on an unidentified item (its magic is off) or one without an enchantment.
[[nodiscard]] const EnchantmentRow* activeEnchantment(const Tables& tables, const Item& item);

// "Unknown" and its type: a weapon's skill ("Unknown sword"), armour's slot ("Unknown helm"), "ring", "amulet",
// "potion", else "item".
[[nodiscard]] std::string unknownName(const ItemRow& row);
// What the screens call it: its row's name and its enchantment's ("Gem ring of Might"); unknownName until identified.
[[nodiscard]] std::string itemName(const Tables& tables, const Item& item);
// The enchantment's line in an info box: "Might +3", "Fire damage 1d6", "Fire resistance +12".
[[nodiscard]] std::string enchantmentText(const EnchantmentRow& enchantment, int amount);
// Its value in gold: its row's times its enchantment's price factor (an unidentified one's shop price: design.md
// Items, for the shops' plan).
[[nodiscard]] int itemValue(const Tables& tables, const Item& item);

// An item written in a table cell (party_default.tsv's items): `id`, `id+enchantment` or `id+enchantment=amount`
// (the amount defaults to the middle of the enchantment's dice). Found as foundItem says. An unknown id, an
// enchantment the item cannot carry (its `applies`) or a bad amount: none, the reason in `error`.
[[nodiscard]] std::optional<Item> parseItem(const Tables& tables, std::string_view text, std::string& error);

#endif
