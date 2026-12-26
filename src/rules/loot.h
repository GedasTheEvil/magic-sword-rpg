#ifndef LOOT_H
#define LOOT_H

// What a corpse carries beside its gold (plan monster-loot, design.md Combat, Death), GL-free: MM's treasure. A monster
// row's `treasure` is a chance and a treasure level (1 to 6); the item is rolled at the kill and stays with the corpse.

#include "../core/rng.h"
#include "item.h"
#include <string>

// An item that can take an enchantment carries one by this chance: ENCHANTED_BASE and ENCHANTED_LEVEL more a treasure
// level, percent. Jewellery always does (a plain ring is worth nothing to its wearer).
constexpr int ENCHANTED_BASE = 10, ENCHANTED_LEVEL = 10;

// The item's treasure level: its row's `treasure` when given (0: never found), else by its value in gold
// (TREASURE_VALUE, loot.cpp). Only weapons, armour, jewellery, potions and scrolls are found.
[[nodiscard]] int treasureLevel(const ItemRow& item);

// What the monster carries, written as parseItem reads it (`ring_gem+of_might=3`); empty: nothing. Its chance first,
// then a kind, an item of that kind at the monster's treasure level or the one below, then an enchantment of that
// level. A row that `carries` one item (plan forest-wildlife) has that, by its chance.
[[nodiscard]] std::string rollLoot(const Tables& tables, const MonsterRow& monster, Rng& rng);

// The same without the chance (plan dungeon-chests): an item of treasure level `level`; empty only when the tables have
// none of it.
[[nodiscard]] std::string rollTreasure(const Tables& tables, int level, Rng& rng);

#endif
