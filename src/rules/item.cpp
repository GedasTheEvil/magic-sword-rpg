#include "item.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/tsv.h"
#include "../world/tables.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <format>
#include <utility>

namespace {

const EnchantmentRow* enchantmentOf(const Tables& tables, const Item& item) {
	return item.enchantment.empty() ? nullptr : tables.enchantment(item.enchantment);
}

// Whether a row can carry an enchantment of `applies`: weapons (melee, ranged), worn items (armour, jewellery).
bool carries(const ItemRow& row, Applies applies) {
	const bool weapon = row.kind == ItemKind::Melee || row.kind == ItemKind::Ranged;
	const bool worn = row.kind == ItemKind::Armour || row.kind == ItemKind::Jewellery;
	switch (applies) {
	case Applies::Weapon:
		return weapon;
	case Applies::Worn:
		return worn;
	case Applies::Any:
		return weapon || worn;
	}
	return false;
}

// The words of an effect in an info box.
constexpr std::array<const char*, EFFECT_NAMES.size()> EFFECT_WORDS = {
	"Might",
	"Intellect",
	"Personality",
	"Endurance",
	"Accuracy",
	"Speed",
	"Hit points",
	"Spell points",
	"Armour",
	"Fire resistance",
	"Air resistance",
	"Water resistance",
	"Earth resistance",
	"Poison resistance",
	"Body resistance",
	"Fire damage",
	"Air damage",
	"Water damage",
	"Earth damage"
};

// An armour slot's type word.
std::string armourWord(Slot slot) {
	switch (slot) {
	case Slot::Head:
		return "helm";
	case Slot::Cloak:
		return "cloak";
	case Slot::Belt:
		return "belt";
	case Slot::Hands:
		return "gauntlets";
	case Slot::Feet:
		return "boots";
	case Slot::OffHand:
		return "shield";
	default:
		return "armour";
	}
}

} // namespace

int identifyDifficulty(const Tables& tables, const Item& item) {
	const ItemRow* row = tables.item(item.id);
	int difficulty = row != nullptr ? row->identify : 0;
	if (const EnchantmentRow* e = enchantmentOf(tables, item))
		difficulty = std::max(difficulty, e->levelMin);
	return difficulty;
}

bool canCarry(const ItemRow& row, const EnchantmentRow& enchantment) { return carries(row, enchantment.applies); }

Item enchanted(Item item, const EnchantmentRow& enchantment, Rng& rng) {
	item.enchantment = enchantment.id;
	if (weaponOnly(enchantment.effect)) { // its dice roll per hit
		item.amount = 0;
		return item;
	}
	item.amount = enchantment.amount.bonus;
	for (int d = 0; d < enchantment.amount.count; d++)
		item.amount += rng.range(1, enchantment.amount.sides);
	return item;
}

std::string itemKey(const Item& item) {
	if (item.enchantment.empty())
		return item.id;
	return item.amount == 0 ? item.id + "+" + item.enchantment
							: std::format("{}+{}={}", item.id, item.enchantment, item.amount);
}

Item knownItem(const ItemRow& row) { return Item{.id = row.id, .power = row.power}; }

Item foundItem(const Tables& tables, std::string id, std::string enchantment, int amount) {
	Item item{std::move(id), std::move(enchantment), amount, true};
	item.identified = identifyDifficulty(tables, item) == 0;
	if (const ItemRow* row = tables.item(item.id))
		item.power = row->power;
	return item;
}

const EnchantmentRow* activeEnchantment(const Tables& tables, const Item& item) {
	return item.identified && !item.broken ? enchantmentOf(tables, item) : nullptr;
}

int repairDifficulty(const Tables& tables, const Item& item) {
	return std::max(1, (itemValue(tables, item) + REPAIR_VALUE_STEP - 1) / REPAIR_VALUE_STEP);
}

const ItemRow* workingRow(const Tables& tables, const Item& item) {
	return item.empty() || item.broken ? nullptr : tables.item(item.id);
}

std::string itemType(const ItemRow& row) {
	if (!row.type.empty())
		return row.type;
	std::string type = "item";
	if (row.skill != Skill::None)
		type = SKILL_NAMES[std::to_underlying(row.skill)];
	else
		switch (row.kind) {
		case ItemKind::Melee:
		case ItemKind::Ranged:
			type = "weapon";
			break;
		case ItemKind::Armour:
			type = armourWord(row.slot.value_or(Slot::Body));
			break;
		case ItemKind::Jewellery:
			type = row.slot == Slot::Ring ? "ring" : "amulet";
			break;
		case ItemKind::Potion:
			type = "potion";
			break;
		case ItemKind::Reagent:
			type = "reagent";
			break;
		case ItemKind::Quest:
			type = "quest item";
			break;
		case ItemKind::Book:
			type = row.teaches.empty() ? "book" : "spell book";
			break;
		case ItemKind::Rune:
			type = "rune stone";
			break;
		case ItemKind::Scroll: // plan spell-scrolls
			type = row.script == Script::Runes ? "rune stick" : "scroll";
			break;
		case ItemKind::Misc:
			break;
		}
	std::ranges::replace(type, '_', ' ');
	type[0] = static_cast<char>(type[0] - 'a' + 'A');
	return type;
}

std::string unknownName(const ItemRow& row) {
	std::string type = "item";
	switch (row.kind) {
	case ItemKind::Melee:
	case ItemKind::Ranged:
		type = SKILL_NAMES[std::to_underlying(row.skill)];
		break;
	case ItemKind::Armour:
		type = armourWord(row.slot.value_or(Slot::Body));
		break;
	case ItemKind::Jewellery:
		type = row.slot == Slot::Ring ? "ring" : "amulet";
		break;
	case ItemKind::Potion:
		type = "potion";
		break;
	case ItemKind::Reagent:
	case ItemKind::Quest:
	case ItemKind::Book:
	case ItemKind::Misc:
	case ItemKind::Rune:
	case ItemKind::Scroll:
		break;
	}
	return "Unknown " + type;
}

std::string itemName(const Tables& tables, const Item& item) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr)
		return item.id;
	if (!item.identified)
		return unknownName(*row);
	const EnchantmentRow* e = enchantmentOf(tables, item);
	return e != nullptr ? row->name + " " + e->name : row->name;
}

std::string enchantmentText(const EnchantmentRow& enchantment, int amount) {
	const char* words = EFFECT_WORDS[std::to_underlying(enchantment.effect)];
	if (weaponOnly(enchantment.effect))
		return std::format("{} {}", words, diceText(enchantment.amount));
	return std::format("{} {:+}", words, amount);
}

int itemValue(const Tables& tables, const Item& item) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr)
		return 0;
	const EnchantmentRow* e = enchantmentOf(tables, item);
	const float factor = e != nullptr ? e->priceFactor : 1.f;
	return static_cast<int>(std::lround(static_cast<float>(row->value) * factor));
}

std::optional<Item> parseItem(const Tables& tables, std::string_view text, std::string& error) {
	if (text.ends_with('!')) { // broken (plan repair-skill)
		std::optional<Item> item = parseItem(tables, text.substr(0, text.size() - 1), error);
		if (item)
			item->broken = true;
		return item;
	}
	const size_t plus = text.find('+');
	const std::string id(text.substr(0, plus));
	const ItemRow* row = tables.item(id);
	if (row == nullptr) {
		error = "no item '" + id + "' (content/tables/items/)";
		return std::nullopt;
	}
	if (plus == std::string_view::npos)
		return foundItem(tables, id);
	const std::string_view rest = text.substr(plus + 1);
	const size_t equals = rest.find('=');
	const std::string enchantment(rest.substr(0, equals));
	const EnchantmentRow* e = tables.enchantment(enchantment);
	if (e == nullptr) {
		error = "no enchantment '" + enchantment + "' (content/tables/enchantments.tsv)";
		return std::nullopt;
	}
	if (!carries(*row, e->applies)) {
		error = std::format(
			"'{}' cannot carry '{}' (applies: {})",
			id,
			enchantment,
			APPLIES_NAMES[std::to_underlying(e->applies)]
		);
		return std::nullopt;
	}
	int amount = weaponOnly(e->effect) ? 0 : (e->amount.min() + e->amount.max()) / 2;
	if (equals != std::string_view::npos) {
		if (weaponOnly(e->effect)) {
			error = std::format("'{}': a damage enchantment takes no amount (its dice roll per hit)", text);
			return std::nullopt;
		}
		const std::string_view number = rest.substr(equals + 1);
		const auto [end, ec] = std::from_chars(number.data(), number.data() + number.size(), amount);
		if (ec != std::errc{} || end != number.data() + number.size() || amount < e->amount.min() ||
			amount > e->amount.max()) {
			error = std::format(
				"'{}': the amount is not a number from {} to {} ({})",
				text,
				e->amount.min(),
				e->amount.max(),
				diceText(e->amount)
			);
			return std::nullopt;
		}
	}
	return foundItem(tables, id, enchantment, amount);
}
