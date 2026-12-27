#ifndef TABLES_H
#define TABLES_H

#include "map_lines.h"
#include "../core/paths.h"
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The game's data tables (plan data-tables, design.md Items and Monsters): TSV files in content/tables/ (tsv.h) read
// into typed rows, every cell checked at load. Ids are fixed once a map or another table names them; names may change.
//
//   monsters.tsv       one row per tier of a family (rat, rat_giant, rat_plague)
//   decor.tsv          the models placed in maps (trees, rocks)
//   items/<kind>.tsv   a file per item kind, one id space over all of them
//   enchantments.tsv   the random bonuses on a base item ("of Fire")
//   buildings.tsv      the building screens behind the doors (plan village-npcs)
//   npcs.tsv           the people: inside a building, or walking a region (plans village-npcs, village-walkers)
//
// The files the rows name (models, textures, pictures) are checked by checkTableFiles, which bin/tablecheck and the
// game run.

constexpr const char* TABLES_DIR = CONTENT_DIR "tables";
// The texts a readable item names (plan invitation-letter): <TEXTS_DIR>/<group>/<id>.txt.
constexpr const char* TEXTS_DIR = CONTENT_DIR "texts";

// The rows (plan tables-header-split): a file that reads one includes its header, so a new column rebuilds its readers
// only. rule_names.h: the enums the rules and several tables share.
struct MonsterRow; // monster_row.h
struct Inflicts;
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

struct Tables {
	std::vector<MonsterRow> monsters;
	std::vector<DecorRow> decor;
	std::vector<TextureRow> textures;
	std::vector<ItemRow> items;
	std::vector<EnchantmentRow> enchantments;
	std::vector<BuildingRow> buildings;
	std::vector<NpcRow> npcs;
	std::vector<MonthRow> months; // the year's twelve, in order (plan calendar)
	std::vector<WeekdayRow> weekdays; // the week's seven, Monday first (plan weekdays)
	std::vector<FactionRow> factions; // plan reputation
	std::vector<TrapRow> traps; // plan traps-secret-doors
	std::vector<PlotBuildingRow> plotBuildings; // plan map-stages
	std::vector<SpellRow> spells; // plan magic-normal-spells
	std::vector<AlchemyRow> alchemy; // plan alchemy-base
	std::vector<RuneSignRow> runeSigns; // plan letters-runes
	// What the readable items say (plan invitation-letter): by text id, its paragraphs apart by '\n'.
	std::map<std::string, std::string, std::less<>> texts;

	// In tables.cpp: the rows are whole there.
	Tables();
	~Tables();
	Tables(const Tables& other);
	Tables(Tables&& other) noexcept;
	Tables& operator=(const Tables& other);
	Tables& operator=(Tables&& other) noexcept;

	[[nodiscard]] const MonsterRow* monster(std::string_view id) const;
	[[nodiscard]] const DecorRow* decorRow(std::string_view id) const;
	[[nodiscard]] const TextureRow* texture(std::string_view id) const;
	[[nodiscard]] const ItemRow* item(std::string_view id) const;
	[[nodiscard]] const EnchantmentRow* enchantment(std::string_view id) const;
	[[nodiscard]] const BuildingRow* building(std::string_view id) const;
	[[nodiscard]] const NpcRow* npc(std::string_view id) const;
	[[nodiscard]] const SpellRow* spell(std::string_view id) const;
	[[nodiscard]] const FactionRow* faction(std::string_view id) const;
	[[nodiscard]] const TrapRow* trap(std::string_view id) const;
	[[nodiscard]] const PlotBuildingRow* plotBuilding(std::string_view id) const; // by its building
	// A rune sign's row index, its atlas cell; -1: none.
	[[nodiscard]] int runeSign(std::string_view id) const;
	// The mix of the two (either order); null: none (it explodes, alchemy.h).
	[[nodiscard]] const AlchemyRow* mix(std::string_view a, std::string_view b) const;
	// The text of that id; empty: none.
	[[nodiscard]] std::string_view textOf(std::string_view id) const;
	// The people inside building `id`, in the table's order.
	[[nodiscard]] std::vector<const NpcRow*> peopleIn(std::string_view id) const;
};

// One file's rows from its text, its errors into `errors` (each table checks its own: ids unique in the file, a
// family's tiers, a slot's covers, an effect's group).
std::vector<MonsterRow> parseMonsters(std::string_view text, MapErrors& errors);
std::vector<DecorRow> parseDecor(std::string_view text, MapErrors& errors);
std::vector<TextureRow> parseTextures(std::string_view text, MapErrors& errors);
std::vector<ItemRow> parseItems(std::string_view text, ItemKind kind, MapErrors& errors);
std::vector<EnchantmentRow> parseEnchantments(std::string_view text, MapErrors& errors);
// A coach to a building that is not in the table is an error on its row.
std::vector<BuildingRow> parseBuildings(std::string_view text, MapErrors& errors);
// The people; a building that is not in `buildings` is an error on its row.
std::vector<NpcRow> parseNpcs(std::string_view text, const std::vector<BuildingRow>& buildings, MapErrors& errors);

// The rune signs (rune_signs.tsv, plan letters-runes): id, meaning, origin; at most one in RUNE_BORROWED_PER borrowed.
std::vector<RuneSignRow> parseRuneSigns(std::string_view text, MapErrors& errors);
// A rune item's `signs` cell: sign ids apart by spaces, a `+` before the dominant one (`sun +fire tree`); none: a
// token that is not an id.
std::optional<std::vector<RuneMark>> parseRuneMarks(std::string_view text);

// The months: twelve rows, January first (their ids `january` to `december`, in order).
std::vector<MonthRow> parseMonths(std::string_view text, MapErrors& errors);
// The weekdays (plan weekdays): seven rows, Monday first (their ids `monday` to `sunday`, in order).
std::vector<WeekdayRow> parseWeekdays(std::string_view text, MapErrors& errors);
std::vector<FactionRow> parseFactions(std::string_view text, MapErrors& errors);
std::vector<TrapRow> parseTraps(std::string_view text, MapErrors& errors); // plan traps-secret-doors
std::vector<PlotBuildingRow> parsePlotBuildings(std::string_view text, MapErrors& errors); // plan map-stages
// The `faction` line of a map's header (plan reputation) names a row of factions.tsv; one inherited is checked where it
// is written.
void checkFaction(const MapHeader& header, const Tables& tables, MapErrors& errors);
// The spells (plan magic-normal-spells): a magic school, a rank, the per-rank cells (four values apart by spaces, one
// value for every rank, `-` none at a rank): amount `BASE:PER_LEVEL[:PERCENT]` (dice), size a number, length
// `MINUTES:PER_LEVEL`. src/world/spell_table.cpp.
std::vector<SpellRow> parseSpells(std::string_view text, MapErrors& errors);
// A spell's cell of one rank's amount, size or length (`4:1d3`, `6`, `60:5`); none: not one.
std::optional<SpellAmount> parseSpellAmount(std::string_view text);
std::optional<SpellLength> parseSpellLength(std::string_view text);

// The mixes (alchemy.tsv, plan alchemy-base): inputs and result items of `tables` (the result a potion), a rank or
// `none`, each pair once (either order).
std::vector<AlchemyRow> parseAlchemy(std::string_view text, const Tables& tables, MapErrors& errors);

// Adds one kind's items to `tables`; an id another file already has is an error (one id space over the kinds). A
// reagent's plant not in `tables.decor` is an error on its row (plan foraging).
void addItems(Tables& tables, std::vector<ItemRow> rows, MapErrors& errors);

// A text file's paragraphs (plan invitation-letter): its lines joined by spaces, a blank line between two paragraphs,
// `#` lines left out; the paragraphs apart by '\n'.
std::string parseText(std::string_view text);

// Loads every table under `dir` (TABLES_DIR), and the items' texts from `textsDir` (a missing one is an error on the
// item's row); its errors as `dir/items/melee.tsv:12: damage: '3x4' is not dice`.
std::optional<Tables>
loadTables(const std::string& dir, std::vector<std::string>& errors, const std::string& textsDir = TEXTS_DIR);

// The files the rows name, under `mediaDir` (MEDIA_DIR): models (a monster's required clips too), textures, inventory
// pictures (their grid size too). A missing one is an error with the row's file and line.
void checkTableFiles(
	const Tables& tables,
	const std::string& tablesDir,
	const std::string& mediaDir,
	std::vector<std::string>& errors
);

#endif
