#ifndef ITEM_H
#define ITEM_H

#include "../core/rng.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include <optional>
#include <string>
#include <string_view>

// An oil on a weapon (plan weapon-oils, weapon_oils.h): extra damage of its type a hit, until a game time.
struct Coat {
	DamageType type = DamageType::Poison;
	int damage = 0; // 0: no coat
	double until = 0.0; // game minutes (GameTime::minutes): it wears off then
	bool drain = false; // `damage` is what a drain takes a tick after the hit, not the hit's (plan alchemy-elements)

	[[nodiscard]] bool on() const { return damage > 0; }
	[[nodiscard]] bool operator==(const Coat&) const = default;
};

// Percent of the hits that would break a hardened item that leave it whole (plan alchemy-master; breakWorn, combat.h).
constexpr int HARDENED_SAVES = 80;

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
	// A potion's power (plan alchemy-base): a brewed one's by brew's rule (alchemy.h), a bought or found one its row's
	// fixed `power`. A reagent's is its row's, never this.
	int power = 0;
	// Broken by a monster's hit (plan repair-skill): it stays worn but gives nothing (no armour, damage or
	// enchantment; a broken weapon fights as a fist) until mended (repair, character.h; a shop's repairFor).
	bool broken = false;
	Coat coat; // a weapon's oil (plan weapon-oils)
	bool hardened = false; // for good (plan alchemy-master): HARDENED_SAVES % of the hits that would break it do not

	[[nodiscard]] bool empty() const { return id.empty(); }
	[[nodiscard]] bool operator==(const Item&) const = default;
};

// The Identify item power it needs (identifyPower, character.h): the larger of its row's `identify` and its
// enchantment's lowest treasure level; 0 for a plain item, always known.
[[nodiscard]] int identifyDifficulty(const Tables& tables, const Item& item);
// The Repair power it needs (plan repair-skill; repairPower, character.h): its value (itemValue) over
// REPAIR_VALUE_STEP gold, rounded up, at least 1.
constexpr int REPAIR_VALUE_STEP = 30;
[[nodiscard]] int repairDifficulty(const Tables& tables, const Item& item);
// Its row while it works: none for an empty or a broken item (plan repair-skill), the one gate of a worn item's
// armour and damage.
[[nodiscard]] const ItemRow* workingRow(const Tables& tables, const Item& item);
// The item as a shop sells it or a skill starts with it: known, a potion at its row's power.
[[nodiscard]] Item knownItem(const ItemRow& row);
// The item as found: identified when its difficulty is 0, a potion at its row's power.
[[nodiscard]] Item foundItem(const Tables& tables, std::string id, std::string enchantment = {}, int amount = 0);

// Whether the row can carry the enchantment (its `applies`): weapons (melee, ranged), worn items (armour, jewellery).
[[nodiscard]] bool canCarry(const ItemRow& row, const EnchantmentRow& enchantment);

// The item with the enchantment on it, its amount rolled (plans magic-shop, monster-loot).
[[nodiscard]] Item enchanted(Item item, const EnchantmentRow& enchantment, Rng& rng);
// The item as parseItem reads it: `sword`, `ring_gem+of_might=3`, `sword+of_fire`.
[[nodiscard]] std::string itemKey(const Item& item);

// Its enchantment while it works: none on an unidentified or a broken item (its magic is off) or one without an
// enchantment.
[[nodiscard]] const EnchantmentRow* activeEnchantment(const Tables& tables, const Item& item);

// Its info box's Type (plan item-info-box): its row's `type`, else from its skill ("Sword", "Light armour", "Shield"),
// its slot ("Helm", "Ring") or its kind ("Potion", "Spell book", "Rune stone", "Quest item").
[[nodiscard]] std::string itemType(const ItemRow& row);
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
// (the amount defaults to the middle of the enchantment's dice), a trailing `!` broken (plan repair-skill: `sword!`).
// Found as foundItem says. An unknown id, an enchantment the item cannot carry (its `applies`) or a bad amount: none,
// the reason in `error`.
[[nodiscard]] std::optional<Item> parseItem(const Tables& tables, std::string_view text, std::string& error);

#endif
