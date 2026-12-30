#include "loot.h"
#include "../core/rng.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <vector>

namespace {
// The most gold an item of each treasure level is worth; dearer: the highest level.
constexpr std::array<int, MAX_TREASURE_LEVEL - 1> TREASURE_VALUE = {30, 60, 120, 300, 700};
constexpr std::array<ItemKind, 5> FOUND =
	{ItemKind::Melee, ItemKind::Ranged, ItemKind::Armour, ItemKind::Jewellery, ItemKind::Potion};
constexpr ItemKind SCROLLS = ItemKind::Scroll;

// An item's weight among the finds of its kind: above the last value the levels no longer tell the good from the best,
// so the chance falls as the value rises (plan sword-types: 3500 gold is a fifth as likely as 700).
int findWeight(const ItemRow& item) {
	constexpr int EVEN = 1000;
	return EVEN * TREASURE_VALUE.back() / std::max(item.value, TREASURE_VALUE.back());
}

const ItemRow& pickFind(const std::vector<const ItemRow*>& items, Rng& rng) {
	int total = 0;
	for (const ItemRow* item : items)
		total += findWeight(*item);
	int roll = rng.below(total);
	for (const ItemRow* item : items) {
		roll -= findWeight(*item);
		if (roll < 0)
			return *item;
	}
	return *items.back();
}
} // namespace

int treasureLevel(const ItemRow& item) {
	if (item.kind != SCROLLS && !std::ranges::contains(FOUND, item.kind))
		return 0;
	if (item.treasure)
		return *item.treasure;
	const auto at = std::ranges::find_if(TREASURE_VALUE, [&](int most) { return item.value <= most; });
	return static_cast<int>(at - TREASURE_VALUE.begin()) + 1;
}

std::string rollLoot(const Tables& tables, const MonsterRow& monster, Rng& rng) {
	if (!monster.carries.empty()) // plan forest-wildlife
		return rng.percent(monster.carriesPercent) ? monster.carries : std::string{};
	if (monster.treasureLevel < 1 || !rng.percent(monster.treasurePercent))
		return {};
	return rollTreasure(tables, monster.treasureLevel, rng);
}

std::string rollTreasure(const Tables& tables, int level, Rng& rng) {
	std::vector<ItemKind> kinds;
	std::vector<const ItemRow*> items;
	for (const ItemRow& item : tables.items)
		if (const int at = treasureLevel(item); at > 0 && (at == level || at == level - 1)) {
			items.push_back(&item);
			if (!std::ranges::contains(kinds, item.kind))
				kinds.push_back(item.kind);
		}
	if (items.empty())
		return {};
	const ItemKind kind = kinds[static_cast<size_t>(rng.below(static_cast<int>(kinds.size())))];
	std::erase_if(items, [&](const ItemRow* item) { return item->kind != kind; });
	const ItemRow& item = pickFind(items, rng);

	std::vector<const EnchantmentRow*> enchantments;
	for (const EnchantmentRow& e : tables.enchantments)
		if (e.levelMin <= level && level <= e.levelMax && canCarry(item, e))
			enchantments.push_back(&e);
	const int chance = kind == ItemKind::Jewellery ? 100 : ENCHANTED_BASE + ENCHANTED_LEVEL * level;
	if (enchantments.empty() || !rng.percent(chance))
		return item.id;
	return itemKey(enchanted(
		knownItem(item),
		*enchantments[static_cast<size_t>(rng.below(static_cast<int>(enchantments.size())))],
		rng
	));
}
