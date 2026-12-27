#ifndef TABLES_FWD_H
#define TABLES_FWD_H

#include <cstdint>

// The rows (plan tables-header-split): a file that reads one includes its header, so a new column rebuilds its readers
// only. rule_names.h: the enums the rules and several tables share.
// A header that takes the tables or a row by reference needs only this (plan party-tables-split).
struct Tables; // tables.h
struct MonsterRow; // monster_row.h
struct Inflicts;
struct HourSteps;
struct DecorRow; // decor_row.h
struct TextureRow;
struct ItemRow; // item_row.h
struct EnchantmentRow;
struct AlchemyRow;
struct RuneSignRow;
struct RuneMark;
enum class ItemKind : std::uint8_t; // rule_names.h
struct BuildingRow; // people_row.h
struct CoachRoute;
struct NpcRow;
struct MonthRow; // calendar_row.h
struct WeekdayRow;
struct FactionRow;
struct TrapRow; // trap_row.h
struct PlotBuildingRow; // plot_row.h
struct SpellRow; // spell_row.h
struct SpellAmount;
struct SpellLength;

#endif
