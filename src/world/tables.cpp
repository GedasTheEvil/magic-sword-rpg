#include "tables.h"
#include "calendar_row.h"
#include "decor_row.h"
#include "item_row.h"
#include "monster_row.h"
#include "map_stages.h"
#include "people_row.h"
#include "plot_row.h"
#include "spell_row.h"
#include "trap_row.h"
#include "../core/paths.h"

#include "png_grid.h"
#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <sstream>
#include <type_traits>
#include <utility>

Tables::Tables() = default;
Tables::~Tables() = default;
Tables::Tables(const Tables& other) = default;
Tables::Tables(Tables&& other) noexcept = default;
Tables& Tables::operator=(const Tables& other) = default;
Tables& Tables::operator=(Tables&& other) noexcept = default;

const ClipFiles& clipFiles(ClipSet set) {
	switch (set) {
	case ClipSet::Monster:
		return MONSTER_CLIPS;
	case ClipSet::SandBurrower:
		return SAND_BURROWER_CLIPS;
	case ClipSet::Thrower:
		return THROWER_CLIPS;
	case ClipSet::Ambush:
		return AMBUSH_CLIPS;
	case ClipSet::AmbushHop:
		return AMBUSH_HOP_CLIPS;
	case ClipSet::Coiled:
		return COILED_CLIPS;
	case ClipSet::Floating:
		return FLOATING_CLIPS;
	case ClipSet::Villager:
		return VILLAGER_CLIPS;
	case ClipSet::Rising:
		return RISING_CLIPS;
	case ClipSet::Animal:
		return ANIMAL_CLIPS;
	}
	return MONSTER_CLIPS;
}

const char* modelFolder(ClipSet set) { return set == ClipSet::Villager ? "villagers" : "monsters"; }

bool weaponOnly(Effect effect) {
	return effect == Effect::DamageFire || effect == Effect::DamageAir || effect == Effect::DamageWater ||
		   effect == Effect::DamageEarth;
}

std::string itemFile(ItemKind kind) {
	return std::string("items/") + ITEM_KIND_FILES[std::to_underlying(kind)] + ".tsv";
}

namespace {

template <typename Row> const Row* findRow(const std::vector<Row>& rows, std::string_view id) {
	const auto it = std::ranges::find(rows, id, &Row::id);
	return it == rows.end() ? nullptr : &*it;
}

// Ids unique in one file: the first line of each.
class IdSet {
  public:
	// False (with the error) when the id was seen.
	bool add(TsvReader& r, const std::string& id) {
		const auto [it, fresh] = lines.emplace(id, r.line());
		if (!fresh)
			r.error("id", "'" + id + "' again (first on line " + std::to_string(it->second) + ")");
		return fresh;
	}

  private:
	std::map<std::string, int> lines;
};

// --- Monsters ---

constexpr TsvColumn MONSTER_COLUMNS[] = {
	{"id", true},		 {"name", true},  {"family", true},	 {"tier", true},	{"model", true},
	{"texture"},		 {"size", true},  {"facing"},		 {"clips"},			{"hp", true},
	{"armour"},			 {"attack"},	  {"damage", true},	 {"speed"},			{"xp"},
	{"resist_physical"}, {"resist_fire"}, {"resist_air"},	 {"resist_water"},	{"resist_earth"},
	{"resist_poison"},	 {"resist_body"}, {"resist_mind"},	 {"resist_spirit"}, {"resist_light"},
	{"resist_dark"},	 {"box"},		  {"temper"},		 {"nerve"},			{"sight"},
	{"reach"},			 {"gold"},		  {"flies"},		 {"wander"},		{"undead"},
	{"animal"},			 {"pack"},		  {"shy"},			 {"break"},			{"rise"},
	{"hover"},			 {"opacity"},	  {"inflicts"},		 {"shot"},			{"shot_range"},
	{"shot_type"},		 {"shot_name"},	  {"shot_inflicts"}, {"shot_break"},	{"treasure"},
	{"voice"},			 {"verb"},		  {"enemies"},		 {"walk"},			{"carries"},
	{"hunts"},			 {"stronger"},	  {"weaker"},		 {"keep"},			{"missile"},
	{"shout"},			 {"outlaw"},
};

constexpr TsvColumn MONSTER_HOUR_COLUMNS[] = {{"id", true}, {"sight"}, {"attack"}, {"damage"}};

// A family's base tier is its name alone, the others the family, `_` and a descriptor; each tier once.
void checkFamilies(const std::vector<MonsterRow>& rows, MapErrors& errors) {
	std::map<std::pair<std::string, int>, int> tiers; // (family, tier) -> line
	for (const MonsterRow& m : rows) {
		if (m.tier == 1 && m.id != m.family)
			errors.add(m.line, "id: '" + m.id + "' is tier 1 of family '" + m.family + "': its id is the family's");
		else if (m.tier > 1 && !m.id.starts_with(m.family + "_"))
			errors.add(m.line, "id: '" + m.id + "' does not start with its family '" + m.family + "_'");
		const auto [it, fresh] = tiers.emplace(std::pair{m.family, m.tier}, m.line);
		if (!fresh)
			errors.add(
				m.line,
				"tier: family '" + m.family + "' has tier " + std::to_string(m.tier) + " on line " +
					std::to_string(it->second)
			);
	}
	for (const MonsterRow& m : rows)
		if (m.tier > 1 && !tiers.contains({m.family, 1}))
			errors.add(m.line, "family: '" + m.family + "' has no tier 1 row");
}

// --- Items ---

constexpr TsvColumn COMMON[] = {
	{"id", true},
	{"name", true},
	{"picture"},
	{"model"},
	{"texture"},
	{"value"},
	{"identify"},
	{"treasure"},
	{"type"},
	{"description"}
};
constexpr TsvColumn WEAPON[] = {{"skill", true}, {"rank"}, {"damage", true}, {"attack"}, {"recovery"}, {"doll_offset"}};
constexpr TsvColumn MELEE[] = {{"two_handed"}};
constexpr TsvColumn ARMOUR[] = {{"slot", true}, {"covers"}, {"skill"}, {"rank"}, {"armour"}, {"doll_offset"}};
constexpr TsvColumn JEWELLERY[] = {{"slot", true}, {"doll_offset"}};
// One of text and teaches (plan magic-normal-spells); script, tongue, signs: plan letters-runes.
constexpr TsvColumn BOOK[] = {{"text"}, {"teaches"}, {"script"}, {"tongue"}, {"signs"}};
constexpr TsvColumn RUNE[] = {{"teaches", true}, {"signs"}}; // a rune stone (plan magic-normal-spells)
// A scroll or a rune stick (plan spell-scrolls).
constexpr TsvColumn SCROLL[] = {{"spell", true}, {"level"}, {"rank"}, {"script", true}, {"tongue"}, {"signs"}};
constexpr TsvColumn POTION[] = {
	{"effect"},
	{"amount"},
	{"per_power"},
	{"power"},
	{"says"},
	{"resist"},
	{"resist2"},
	{"coat"},
	{"coat_damage"},
	{"coat_per_power"},
	{"coat_drain"}
};
constexpr TsvColumn REAGENT[] = {{"plant"}, {"power"}}; // plans foraging, alchemy-elements
constexpr TsvColumn MISC[] = {{"use"}, {"lies"}}; // plan map-items
constexpr TsvColumn QUEST[] = {{"text"}, {"lies"}}; // a readable one: the duke's letter (plan invitation-letter)

std::vector<TsvColumn> itemColumns(ItemKind kind) {
	std::vector<TsvColumn> columns(std::begin(COMMON), std::end(COMMON));
	const auto add = [&columns](std::span<const TsvColumn> more) {
		columns.insert(columns.end(), more.begin(), more.end());
	};
	switch (kind) {
	case ItemKind::Melee:
		add(WEAPON);
		add(MELEE);
		break;
	case ItemKind::Ranged:
		add(WEAPON);
		break;
	case ItemKind::Armour:
		add(ARMOUR);
		break;
	case ItemKind::Jewellery:
		add(JEWELLERY);
		break;
	case ItemKind::Book:
		add(BOOK);
		break;
	case ItemKind::Rune:
		add(RUNE);
		break;
	case ItemKind::Scroll:
		add(SCROLL);
		break;
	case ItemKind::Potion:
		add(POTION);
		break;
	case ItemKind::Reagent:
		add(REAGENT);
		break;
	case ItemKind::Quest:
		add(QUEST);
		break;
	case ItemKind::Misc:
		add(MISC);
		break;
	}
	return columns;
}

// The skills of each kind, and the slots armour and jewellery go in.
std::vector<Skill> skillsOf(ItemKind kind) {
	switch (kind) {
	case ItemKind::Melee:
		return {Skill::Sword, Skill::Dagger, Skill::Axe, Skill::Spear, Skill::Mace, Skill::Staff};
	case ItemKind::Ranged:
		return {Skill::Bow, Skill::Crossbow};
	case ItemKind::Armour:
		return {Skill::LightArmour, Skill::MediumArmour, Skill::HeavyArmour, Skill::Shield};
	default:
		return {};
	}
}

std::vector<Slot> slotsOf(ItemKind kind) {
	if (kind == ItemKind::Armour)
		return {Slot::Head, Slot::Body, Slot::Cloak, Slot::Belt, Slot::Hands, Slot::Feet, Slot::OffHand};
	if (kind == ItemKind::Jewellery)
		return {Slot::Neck, Slot::Ring};
	return {};
}

template <typename E, size_t N>
std::optional<E>
readChoice(TsvReader& r, const char* column, const std::array<const char*, N>& names, const std::vector<E>& allowed) {
	const int index = r.choice(column, names, -1);
	if (index < 0)
		return std::nullopt;
	const auto value = static_cast<E>(index);
	if (std::ranges::contains(allowed, value))
		return value;
	std::string list;
	for (E e : allowed)
		list += (list.empty() ? "" : ", ") + std::string(names[std::to_underlying(e)]);
	r.error(column, "'" + std::string(r.cell(column)) + "' is not one of " + list);
	return std::nullopt;
}

// An armour piece's covers: its own slot and the others it takes (`body feet`), each once, none a hand's or a ring's.
std::vector<Slot> readCovers(TsvReader& r, Slot slot) {
	std::vector<Slot> covers{slot};
	bool own = !r.has("covers");
	for (const std::string& name : r.ids("covers")) {
		const auto it = std::ranges::find(SLOT_NAMES, name);
		if (it == SLOT_NAMES.end()) {
			r.error("covers", "'" + name + "' is not a slot");
			continue;
		}
		const auto s = static_cast<Slot>(it - SLOT_NAMES.begin());
		if (s == slot) {
			own = true;
			continue;
		}
		if (s == Slot::Ring || s == Slot::MainHand || s == Slot::Ranged)
			r.error("covers", "armour does not cover '" + name + "'");
		else if (std::ranges::contains(covers, s))
			r.error("covers", "'" + name + "' twice");
		else
			covers.push_back(s);
	}
	if (!own)
		r.error("covers", "does not list the slot '" + std::string(SLOT_NAMES[std::to_underlying(slot)]) + "'");
	return covers;
}

void readWorn(TsvReader& r, ItemRow& item) {
	if (item.kind != ItemKind::Melee && item.kind != ItemKind::Ranged && item.kind != ItemKind::Armour &&
		item.kind != ItemKind::Jewellery)
		return;
	const auto [dx, dy] = r.pair("doll_offset", -1024, 1024);
	item.dollX = dx;
	item.dollY = dy;
	item.dollPlaced = !r.cell("doll_offset").empty();
	switch (item.kind) {
	case ItemKind::Melee:
	case ItemKind::Ranged:
		item.skill = readChoice(r, "skill", SKILL_NAMES, skillsOf(item.kind)).value_or(Skill::None);
		item.rank = static_cast<Rank>(r.choice("rank", RANK_NAMES, 0));
		item.damage = r.dice("damage");
		item.attack = r.integer("attack", -50, 50, 0);
		item.recovery = r.number("recovery", 0.1f, 10.f, 2.f);
		if (item.damage.min() < 0)
			r.error("damage", "can be below 0");
		if (item.kind == ItemKind::Melee) {
			item.twoHanded = r.flag("two_handed");
			item.slot = Slot::MainHand;
			item.covers = {Slot::MainHand};
			if (item.twoHanded)
				item.covers.push_back(Slot::OffHand);
		} else {
			item.slot = Slot::Ranged;
			item.covers = {Slot::Ranged};
		}
		break;
	case ItemKind::Armour:
		item.slot = readChoice(r, "slot", SLOT_NAMES, slotsOf(item.kind));
		item.skill = readChoice(r, "skill", SKILL_NAMES, skillsOf(item.kind)).value_or(Skill::None);
		item.rank = static_cast<Rank>(r.choice("rank", RANK_NAMES, 0));
		item.armour = r.integer("armour", 0, 200, 0);
		if (item.slot) {
			item.covers = readCovers(r, *item.slot);
			if ((*item.slot == Slot::OffHand) != (item.skill == Skill::Shield) && item.skill != Skill::None)
				r.error("skill", "a shield goes in the off hand, and only a shield");
			// Body armour and shields need their skill; a helm, boots, gloves, a belt or a cloak none (MM's way).
			if ((*item.slot == Slot::Body || *item.slot == Slot::OffHand) && item.skill == Skill::None)
				r.error("skill", "body armour and shields need a skill");
		}
		break;
	case ItemKind::Jewellery:
		item.slot = readChoice(r, "slot", SLOT_NAMES, slotsOf(item.kind));
		if (item.slot)
			item.covers = {*item.slot};
		break;
	default:
		break;
	}
}

// --- Enchantments ---

constexpr TsvColumn ENCHANTMENT_COLUMNS[] = {
	{"id", true},
	{"name", true},
	{"applies", true},
	{"effect", true},
	{"amount", true},
	{"levels"},
	{"price_factor"},
};

constexpr TsvColumn DECOR_COLUMNS[] = {
	{"id", true},
	{"name", true},
	{"model", true},
	{"texture"},
	{"fire"},
	{"fire_at"},
	{"box"},
	{"floats"},
	{"speed"},
	{"windows"},
	{"fruit"}
};

// `X Y Z` metres into the row's fire position; an error without three numbers, or with fire_at but no fire.
void readFireAt(TsvReader& r, DecorRow& d) {
	const std::string text = r.text("fire_at");
	if (text.empty()) {
		if (d.fire != FlameKind::None)
			r.error("fire_at", "a fire needs its place (X Y Z metres)");
		return;
	}
	std::istringstream in(text);
	std::string extra;
	if (!(in >> d.fireX >> d.fireY >> d.fireZ) || (in >> extra))
		r.error("fire_at", "'" + text + "' is not X Y Z (metres)");
	else if (!r.has("fire"))
		r.error("fire_at", "without a fire");
}

// One box of the `box` column: `W D H` or `W D H X Z` metres, sizes above 0; none when it is not.
std::optional<CollisionBox> readOneBox(const std::string& text) {
	std::istringstream in(text);
	float w = 0.f, d = 0.f, h = 0.f, x = 0.f, z = 0.f;
	std::string extra;
	const bool sizes = static_cast<bool>(in >> w >> d >> h);
	const bool offset = sizes && static_cast<bool>(in >> x);
	if (!sizes || (offset && !(in >> z)) || (in >> extra) || w <= 0.f || d <= 0.f || h <= 0.f)
		return std::nullopt;
	return CollisionBox{w / 2.f, d / 2.f, x, z, h};
}

// The `box` column (BoxColumn): `none`, or boxes split by `;`, each `W D H` or `W D H X Z` metres.
BoxColumn readBox(TsvReader& r) {
	const std::string text = r.text("box");
	if (text.empty())
		return {};
	if (text == "none")
		return {false, {}};
	BoxColumn column;
	std::istringstream parts(text);
	for (std::string part; std::getline(parts, part, ';');) {
		const std::optional<CollisionBox> box = readOneBox(part);
		if (!box) {
			r.error(
				"box",
				"'" + text + "' is not W D H or W D H X Z (metres, sizes above 0; several split by ;), or none"
			);
			return {};
		}
		column.boxes.push_back(*box);
	}
	if (text.back() == ';') {
		r.error("box", "'" + text + "' ends with ;");
		return {};
	}
	return column;
}

constexpr TsvColumn TEXTURE_COLUMNS[] = {{"id", true}, {"picture"}, {"surface", true}};

// --- Buildings and people (plan village-npcs) ---

constexpr TsvColumn MONTH_COLUMNS[] = {{"id", true}, {"lithuanian", true}, {"name", true}};
constexpr const char* MONTH_IDS[] = {
	"january",
	"february",
	"march",
	"april",
	"may",
	"june",
	"july",
	"august",
	"september",
	"october",
	"november",
	"december",
};
constexpr TsvColumn WEEKDAY_COLUMNS[] = {{"id", true}, {"lithuanian", true}, {"name", true}}; // plan weekdays
constexpr TsvColumn FACTION_COLUMNS[] = {{"id", true}, {"name", true}}; // plan reputation
constexpr TsvColumn PLOT_COLUMNS[] = // plan map-stages
	{{"building", true}, {"built", true}, {"burnt"}, {"days", true}, {"door", true}, {"scaffold"}};
constexpr TsvColumn TRAP_COLUMNS[] = // plan traps-secret-doors
	{{"id", true}, {"name", true}, {"in_chest", true}, {"type", true}, {"damage", true}, {"hits", true}, {"condition"}};
constexpr const char* WEEKDAY_IDS[] = {"monday", "tuesday", "wednesday", "thursday", "friday", "saturday", "sunday"};
constexpr TsvColumn BUILDING_COLUMNS[] =
	{{"id", true}, {"name", true}, {"picture", true}, {"text"}, {"coach"}, {"heal"}, {"donate"}, {"cure"}, {"steam"}};
constexpr TsvColumn NPC_COLUMNS[] = {
	{"id", true},
	{"name", true},
	{"role", true},
	{"info", true},
	{"portrait"},
	{"building"},
	{"talk"},
	{"model"},
	{"texture"},
	{"size"},
	{"facing"},
	{"speed"},
	{"speaks"},
	{"fights"},
	{"moves"}, // plan fort-steward
};

} // namespace

const MonsterRow* Tables::monster(std::string_view id) const { return findRow(monsters, id); }
const DecorRow* Tables::decorRow(std::string_view id) const { return findRow(decor, id); }
const TextureRow* Tables::texture(std::string_view id) const { return findRow(textures, id); }
const ItemRow* Tables::item(std::string_view id) const { return findRow(items, id); }
const EnchantmentRow* Tables::enchantment(std::string_view id) const { return findRow(enchantments, id); }
const BuildingRow* Tables::building(std::string_view id) const { return findRow(buildings, id); }
const NpcRow* Tables::npc(std::string_view id) const { return findRow(npcs, id); }
void checkFaction(const MapHeader& header, const Tables& tables, MapErrors& errors) {
	const HeaderValue& f = header.faction;
	if (f.line != 0 && !f.value.empty() && tables.faction(f.value) == nullptr)
		errors.add(f.line, "unknown faction '" + f.value + "' (not in factions.tsv)");
}

const FactionRow* Tables::faction(std::string_view id) const {
	const auto it = std::ranges::find(factions, id, &FactionRow::id);
	return it == factions.end() ? nullptr : &*it;
}

const PlotBuildingRow* Tables::plotBuilding(std::string_view id) const {
	const auto it = std::ranges::find(plotBuildings, id, &PlotBuildingRow::building);
	return it == plotBuildings.end() ? nullptr : &*it;
}
const TrapRow* Tables::trap(std::string_view id) const { return findRow(traps, id); }

const SpellRow* Tables::spell(std::string_view id) const { return findRow(spells, id); }

int Tables::runeSign(std::string_view id) const {
	const auto it = std::ranges::find(runeSigns, id, &RuneSignRow::id);
	return it == runeSigns.end() ? -1 : static_cast<int>(it - runeSigns.begin());
}

const AlchemyRow* Tables::mix(std::string_view a, std::string_view b) const {
	for (const AlchemyRow& row : alchemy)
		if ((row.input1 == a && row.input2 == b) || (row.input1 == b && row.input2 == a))
			return &row;
	return nullptr;
}

namespace {
constexpr TsvColumn ALCHEMY_COLUMNS[] = {{"input1", true}, {"input2", true}, {"result", true}, {"rank", true}};
constexpr std::array<const char*, RANKS + 1> MIX_RANK_NAMES = {"none", "normal", "expert", "master", "grandmaster"};
} // namespace

std::vector<AlchemyRow> parseAlchemy(std::string_view text, const Tables& tables, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, ALCHEMY_COLUMNS, errors);
	std::vector<AlchemyRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		AlchemyRow a;
		a.line = row.line;
		a.input1 = r.id("input1");
		a.input2 = r.id("input2");
		a.result = r.id("result");
		if (const int rank = r.choice("rank", MIX_RANK_NAMES, 0); rank > 0)
			a.rank = static_cast<Rank>(rank - 1);
		for (const char* column : {"input1", "input2", "result"})
			if (const std::string id(r.cell(column)); !id.empty() && tables.item(id) == nullptr)
				r.error(column, "'" + id + "' is not an item");
		if (const ItemRow* result = tables.item(a.result); result != nullptr && result->kind != ItemKind::Potion)
			r.error("result", "'" + a.result + "' is not a potion");
		for (const AlchemyRow& first : rows)
			if ((first.input1 == a.input1 && first.input2 == a.input2) ||
				(first.input1 == a.input2 && first.input2 == a.input1))
				r.error("input2", "the pair again (first on line " + std::to_string(first.line) + ")");
		if (r.rowOk())
			rows.push_back(std::move(a));
	}
	return rows;
}

std::string_view Tables::textOf(std::string_view id) const {
	const auto it = texts.find(id);
	return it == texts.end() ? std::string_view{} : std::string_view(it->second);
}

std::string parseText(std::string_view text) {
	std::string out, paragraph;
	const auto end = [&] {
		if (paragraph.empty())
			return;
		out += (out.empty() ? "" : "\n") + paragraph;
		paragraph.clear();
	};
	std::istringstream in{std::string(text)};
	for (std::string line; std::getline(in, line);) {
		const size_t first = line.find_first_not_of(" \t\r");
		if (first == std::string::npos) {
			end();
			continue;
		}
		if (line[first] == '#')
			continue;
		const size_t last = line.find_last_not_of(" \t\r");
		paragraph += (paragraph.empty() ? "" : " ") + line.substr(first, last - first + 1);
	}
	end();
	return out;
}

std::vector<const NpcRow*> Tables::peopleIn(std::string_view id) const {
	std::vector<const NpcRow*> out;
	for (const NpcRow& n : npcs)
		if (n.building == id)
			out.push_back(&n);
	return out;
}

namespace {

// An `inflicts` or `shot_inflicts` cell (plan party-conditions): `CONDITION PERCENT%`; empty: none.
Inflicts readInflicts(TsvReader& r, const char* column) {
	Inflicts out;
	if (!r.has(column))
		return out;
	std::istringstream words{std::string(r.cell(column))};
	std::string condition, rest;
	char sign = 0;
	words >> condition >> out.percent >> sign;
	const auto name = std::ranges::find(CONDITION_NAMES, condition);
	out.condition = name == CONDITION_NAMES.end() ? Condition::Good
												  : static_cast<Condition>(name - CONDITION_NAMES.begin());
	const bool given = out.condition != Condition::Good && out.condition != Condition::Unconscious &&
					   out.condition != Condition::Dead; // those are the health's
	if (!words || sign != '%' || words >> rest || !given || out.percent < 1 || out.percent > 100)
		r.error(column, "'" + std::string(r.cell(column)) + "' is not CONDITION PERCENT% (poisoned 20%)");
	return out;
}

// The `shot` columns: an archer's arrow (plan village-guards) or, with a type, a spell (plan monster-spells).
void readShot(TsvReader& r, MonsterRow& m) {
	m.shot = r.dice("shot");
	m.shotRange = r.number("shot_range", 0.f, 100.f, 0.f);
	if (r.has("shot") != (m.shotRange > 0.f))
		r.error("shot", "a shot needs its dice and its shot_range");
	if (m.shotRange > 0.f && (m.shotRange <= m.reach || m.shot.min() < 0))
		r.error("shot_range", "past the reach, its dice not below 0");
	m.shotType = static_cast<DamageType>(r.choice("shot_type", DAMAGE_TYPE_NAMES, 0));
	m.shotName = r.text("shot_name");
	m.shotInflicts = readInflicts(r, "shot_inflicts");
	m.shotBreaks = r.integer("shot_break", 0, 100, 0);
	if ((m.shotType != DamageType::Physical) != !m.shotName.empty())
		r.error("shot_name", "a shot with a type (a spell) needs its name, and only it");
	// Plan bandits-thieves.
	m.keep = r.number("keep", 0.f, 100.f, 0.f);
	if (m.keep > 0.f && (m.keep <= m.reach || m.keep >= m.shotRange))
		r.error("keep", "between its reach and its shot_range");
	m.missile = r.id("missile", "");
	if (!m.missile.empty() && m.shotType != DamageType::Physical)
		r.error("missile", "a spell flies as a ball");
	for (const char* column : {"shot_type", "shot_inflicts", "shot_break", "missile"})
		if (r.has(column) && m.shotRange <= 0.f)
			r.error(column, "only with a shot");
}

// A `treasure` cell (plan monster-loot): `PERCENT% LEVEL`.
void readTreasure(TsvReader& r, MonsterRow& m) {
	if (!r.has("treasure"))
		return;
	std::istringstream words{std::string(r.cell("treasure"))};
	std::string rest;
	char sign = 0;
	words >> m.treasurePercent >> sign >> m.treasureLevel;
	if (!words || sign != '%' || words >> rest || m.treasurePercent < 1 || m.treasurePercent > 100 ||
		m.treasureLevel < 1 || m.treasureLevel > MAX_TREASURE_LEVEL)
		r.error("treasure", "'" + std::string(r.cell("treasure")) + "' is not PERCENT% LEVEL (50% 2, a level 1 to 6)");
}

// A `carries` cell (plan forest-wildlife): `ITEM PERCENT%`; loadTables checks the item.
void readCarries(TsvReader& r, MonsterRow& m) {
	if (!r.has("carries"))
		return;
	std::istringstream words{std::string(r.cell("carries"))};
	std::string rest;
	char sign = 0;
	words >> m.carries >> m.carriesPercent >> sign;
	if (!words || sign != '%' || words >> rest || m.carriesPercent < 1 || m.carriesPercent > 100)
		r.error("carries", "'" + std::string(r.cell("carries")) + "' is not ITEM PERCENT% (fox_fur 40%)");
	if (r.has("treasure"))
		r.error("carries", "with a treasure: one or the other");
}

// A `voice` cell (plan animal-sounds): `NAME SECONDS always|day|night METRES`.
void readVoice(TsvReader& r, AnimalVoice& voice) {
	if (!r.has("voice"))
		return;
	std::istringstream words{std::string(r.cell("voice"))};
	std::string hours, rest;
	words >> voice.name >> voice.gap >> hours >> voice.heard;
	const auto name = std::ranges::find(VOICE_HOUR_NAMES, hours);
	if (!words || words >> rest || name == VOICE_HOUR_NAMES.end() || voice.gap < 1.f || voice.heard < 1.f)
		r.error("voice", "'" + std::string(r.cell("voice")) + "' is not NAME SECONDS always|day|night METRES");
	else
		voice.hours = static_cast<VoiceHours>(name - VOICE_HOUR_NAMES.begin());
}

// Rows of one voice share its timer: they say the same of it.
void checkVoices(const std::vector<MonsterRow>& rows, MapErrors& errors) {
	std::map<std::string_view, const MonsterRow*> first;
	for (const MonsterRow& m : rows) {
		if (m.voice.name.empty())
			continue;
		const MonsterRow& other = *first.try_emplace(m.voice.name, &m).first->second;
		if (m.voice != other.voice)
			errors.add(m.line, "voice '" + m.voice.name + "' differs from " + other.id + "'s");
	}
}

// Plans monsters-fight-monsters, wolves-hunt-deer: `enemies` and `hunts` name families of the table, not its own.
void checkEnemies(const std::vector<MonsterRow>& rows, MapErrors& errors) {
	const auto check = [&](const MonsterRow& m, const char* column, const std::vector<std::string>& families) {
		for (const std::string& family : families)
			if (family == m.family || !std::ranges::contains(rows, family, &MonsterRow::family))
				errors.add(m.line, std::string(column) + ": '" + family + "' is not another family");
	};
	for (const MonsterRow& m : rows) {
		check(m, "enemies", m.enemies);
		check(m, "hunts", m.hunts);
	}
}

// A cell of families, by spaces.
std::vector<std::string> readFamilies(const TsvReader& r, const char* column) {
	std::vector<std::string> out;
	std::istringstream families{std::string(r.cell(column))};
	for (std::string family; families >> family;)
		out.push_back(family);
	return out;
}

// A `shout` cell (plan bandits-thieves): lines, a `|` between two.
std::vector<std::string> readShouts(const TsvReader& r) {
	std::vector<std::string> out;
	std::istringstream lines{std::string(r.cell("shout"))};
	for (std::string line; std::getline(lines, line, '|');) {
		const size_t first = line.find_first_not_of(' ');
		if (first != std::string::npos)
			out.push_back(line.substr(first, line.find_last_not_of(' ') - first + 1));
	}
	return out;
}

// The `stronger` and `weaker` hours (plan monster-time-of-day), never the same.
void readHours(TsvReader& r, MonsterRow& m) {
	m.stronger.when = static_cast<HourOf>(r.choice("stronger", HOUR_OF_NAMES, 0));
	m.weaker.when = static_cast<HourOf>(r.choice("weaker", HOUR_OF_NAMES, 0));
	const auto kind = [](HourOf when) { return when == HourOf::Daylight ? HourOf::Day : when; };
	if (m.stronger.when != HourOf::Never && kind(m.stronger.when) == kind(m.weaker.when))
		r.error("weaker", "at the hours it is stronger");
}

} // namespace

std::vector<MonsterRow> parseMonsters(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, MONSTER_COLUMNS, errors);
	std::vector<MonsterRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		MonsterRow m;
		m.line = row.line;
		m.id = r.id("id");
		m.name = r.text("name");
		m.family = r.id("family");
		m.tier = r.integer("tier", 1, TIERS, 1);
		m.model = r.id("model");
		m.texture = r.id("texture", m.model);
		m.size = r.number("size", 0.1f, 30.f, 1.f);
		m.facingDeg = r.number("facing", -360.f, 360.f, 0.f);
		m.clips = static_cast<ClipSet>(r.choice("clips", CLIP_SET_NAMES, 0));
		m.box = readBox(r);
		m.hp = r.integer("hp", 1, 100000, 1);
		m.armour = r.integer("armour", 0, 500, 0);
		m.attack = r.integer("attack", 0, 500, 0);
		m.damage = r.dice("damage");
		if (m.damage.min() < 0)
			r.error("damage", "can be below 0");
		m.speed = r.number("speed", 0.f, 30.f, 0.f);
		m.walk = r.number("walk", 0.f, 30.f, 0.f);
		m.xp = r.integer("xp", 1, 1000000, 1); // all that lives gives experience (plan kill-experience-minimum)
		for (size_t t = 0; t < DAMAGE_TYPE_NAMES.size(); t++)
			m.resist[t] = r.integer(("resist_" + std::string(DAMAGE_TYPE_NAMES[t])).c_str(), WEAKEST, IMMUNE, 0);
		m.temper = static_cast<Temper>(r.choice("temper", TEMPER_NAMES, static_cast<int>(Temper::Hostile)));
		m.nerve = static_cast<Nerve>(r.choice("nerve", NERVE_NAMES, 0));
		m.sight = r.number("sight", 0.f, 200.f, 15.f);
		m.reach = r.number("reach", 0.2f, 20.f, 1.5f);
		m.gold = r.dice("gold");
		if (m.gold.min() < 0)
			r.error("gold", "can be below 0");
		m.flies = r.flag("flies");
		m.wander = r.number("wander", 0.f, 200.f, 0.f);
		m.undead = r.flag("undead");
		m.animal = r.flag("animal"); // plan reputation
		m.outlaw = r.flag("outlaw");
		m.pack = r.flag("pack"); // plan wolves
		m.shy = r.number("shy", 0.f, 50.f, 0.f);
		m.breaks = r.integer("break", 0, 100, 0);
		if (m.shy > 0.f && m.temper != Temper::Timid)
			r.error("shy", "only a timid monster shies");
		m.rise = r.number("rise", 0.f, 50.f, 0.f);
		m.hover = r.number("hover", 0.f, 5.f, 0.f);
		m.opacity = r.number("opacity", 0.1f, 1.f, 1.f);
		if ((m.rise > 0.f) != (m.clips == ClipSet::Rising))
			r.error("rise", "a monster that rises has the clips `rising`, and only it");
		if (m.hover > 0.f && !m.flies)
			r.error("hover", "only a flyer hovers");
		m.inflicts = readInflicts(r, "inflicts");
		readShot(r, m);
		readTreasure(r, m);
		readCarries(r, m);
		readVoice(r, m.voice);
		m.enemies = readFamilies(r, "enemies");
		m.hunts = readFamilies(r, "hunts");
		readHours(r, m);
		m.shouts = readShouts(r);
		if (r.has("verb"))
			m.verb = r.cell("verb");
		if (m.verb.empty())
			m.verb = m.clips == ClipSet::Villager ? "hits" : "bites"; // a person strikes
		if (r.rowOk() && ids.add(r, m.id))
			rows.push_back(std::move(m));
	}
	checkFamilies(rows, errors);
	checkVoices(rows, errors);
	checkEnemies(rows, errors);
	return rows;
}

std::vector<DecorRow> parseDecor(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, DECOR_COLUMNS, errors);
	std::vector<DecorRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		DecorRow d;
		d.line = row.line;
		d.id = r.id("id");
		d.name = r.text("name");
		d.model = r.id("model");
		d.texture = r.id("texture", d.model);
		d.fire = static_cast<FlameKind>(r.choice("fire", FLAME_NAMES, 0));
		readFireAt(r, d);
		d.box = readBox(r);
		if (const std::string floats = r.text("floats"); floats == "yes")
			d.floats = true;
		else if (!floats.empty())
			r.error("floats", "'" + floats + "' is not yes (or empty)");
		d.speed = r.number("speed", 0.4f, 60.f, 0.f);
		d.windows = static_cast<WindowLight>(r.choice("windows", WINDOW_LIGHT_NAMES, 0));
		d.fruit = r.id("fruit"); // plan map-items
		if (r.rowOk() && ids.add(r, d.id))
			rows.push_back(std::move(d));
	}
	for (const DecorRow& d : rows)
		if (!d.fruit.empty() && !std::ranges::contains(rows, d.fruit, &DecorRow::id))
			errors.add(d.line, "fruit: '" + d.fruit + "' is not in decor.tsv");
	return rows;
}

std::vector<TextureRow> parseTextures(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, TEXTURE_COLUMNS, errors);
	std::vector<TextureRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		TextureRow t;
		t.line = row.line;
		t.id = r.id("id");
		t.picture = r.text("picture", "indoor/" + t.id);
		t.surface = static_cast<SurfaceKind>(r.choice("surface", SURFACE_NAMES, 0));
		if (r.rowOk() && ids.add(r, t.id))
			rows.push_back(std::move(t));
	}
	return rows;
}

namespace {

constexpr int DEFAULT_SCROLL_LEVEL = 5, MAX_SCROLL_LEVEL = 60; // plan spell-scrolls

// A book's, scroll's or rune stone's script, tongue and signs (plan letters-runes): a rune stone is in runes; letters
// need a tongue, runes their signs, and neither goes without its script.
void readScript(TsvReader& r, ItemRow& item) {
	const bool stone = item.kind == ItemKind::Rune;
	item.script = stone ? Script::Runes : static_cast<Script>(r.choice("script", SCRIPT_NAMES, 0));
	item.tongue = stone ? std::string{} : r.id("tongue");
	if (const std::string cell = r.text("signs"); !cell.empty()) {
		if (std::optional<std::vector<RuneMark>> marks = parseRuneMarks(cell))
			item.signs = std::move(*marks);
		else
			r.error("signs", "'" + cell + "' is not sign ids (a '+' before the dominant one)");
	}
	if (item.script == Script::Letters && item.tongue.empty())
		r.error("tongue", "a book in letters needs its tongue");
	if (item.script != Script::Letters && !item.tongue.empty())
		r.error("tongue", "only a book in letters has a tongue");
	if (item.script == Script::Runes && !stone && item.signs.empty())
		r.error("signs", "a book in runes needs its signs");
	if (item.script != Script::Runes && !item.signs.empty())
		r.error("signs", "only an item in runes has signs");
}

} // namespace

std::optional<std::vector<RuneMark>> parseRuneMarks(std::string_view text) {
	std::vector<RuneMark> marks;
	for (const auto part : std::views::split(text, ' ')) {
		std::string_view token(part.begin(), part.end());
		if (token.empty())
			continue;
		RuneMark mark;
		if (token.starts_with('+')) {
			mark.big = true;
			token.remove_prefix(1);
		}
		if (!isId(token))
			return std::nullopt;
		mark.id = token;
		marks.push_back(std::move(mark));
	}
	if (marks.empty())
		return std::nullopt;
	return marks;
}

constexpr TsvColumn RUNE_SIGN_COLUMNS_TSV[] = {{"id", true}, {"meaning", true}, {"origin", true}};

std::vector<RuneSignRow> parseRuneSigns(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, RUNE_SIGN_COLUMNS_TSV, errors);
	std::vector<RuneSignRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		RuneSignRow sign;
		sign.line = row.line;
		sign.id = r.id("id");
		sign.meaning = r.text("meaning");
		sign.origin = static_cast<RuneOrigin>(r.choice("origin", RUNE_ORIGIN_NAMES, 0));
		if (r.rowOk() && ids.add(r, sign.id))
			rows.push_back(std::move(sign));
	}
	const auto borrowed = std::ranges::count(rows, RuneOrigin::Borrowed, &RuneSignRow::origin);
	if (borrowed * RUNE_BORROWED_PER > std::ssize(rows))
		errors.add(
			rows.empty() ? 0 : rows.back().line,
			std::format(
				"origin: {} of {} signs are borrowed: at most one in {}, the nature signs stay dominant",
				borrowed,
				rows.size(),
				RUNE_BORROWED_PER
			)
		);
	return rows;
}

// `food N` or `skill_points N` (plan map-items).
void readUse(TsvReader& r, ItemRow& item) {
	std::istringstream cell{std::string(r.cell("use"))};
	std::string what, more;
	if (!(cell >> what))
		return;
	const auto* it = std::ranges::find(ITEM_USE_NAMES, what);
	if (it == ITEM_USE_NAMES.end() || it == ITEM_USE_NAMES.begin() || !(cell >> item.useAmount) || item.useAmount < 1 ||
		cell >> more)
		r.error("use", "'" + std::string(r.cell("use")) + "' is not food N or skill_points N");
	else
		item.use = static_cast<ItemUse>(it - ITEM_USE_NAMES.begin());
}

std::vector<ItemRow> parseItems(std::string_view text, ItemKind kind, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	const std::vector<TsvColumn> columns = itemColumns(kind);
	TsvReader r(tsv, columns, errors);
	std::vector<ItemRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		ItemRow item;
		item.kind = kind;
		item.line = row.line;
		item.id = r.id("id");
		item.name = r.text("name");
		item.picture = r.id("picture", item.id);
		item.model = r.id("model");
		item.texture = r.id("texture", item.model);
		if (item.model.empty() && !item.texture.empty())
			r.error("texture", "without a model");
		item.value = r.integer("value", 0, 1000000, 0);
		item.identify = r.integer("identify", 0, MAX_TREASURE_LEVEL, 0);
		if (r.has("treasure"))
			item.treasure = r.integer("treasure", 0, MAX_TREASURE_LEVEL, 0);
		item.type = r.text("type");
		item.description = r.text("description");
		readWorn(r, item);
		if (kind == ItemKind::Book || kind == ItemKind::Rune) {
			item.text = kind == ItemKind::Book ? r.id("text") : std::string{};
			item.teaches = r.id("teaches");
			if (kind == ItemKind::Book && item.text.empty() && item.teaches.empty())
				r.error("text", "a book needs a text or a spell it teaches");
			readScript(r, item);
		}
		if (kind == ItemKind::Scroll) { // plan spell-scrolls
			item.casts = r.id("spell");
			item.castLevel = r.integer("level", 1, MAX_SCROLL_LEVEL, DEFAULT_SCROLL_LEVEL);
			item.castRank = static_cast<Rank>(r.choice("rank", RANK_NAMES, 0));
			readScript(r, item);
			if (item.script == Script::None)
				r.error("script", "a scroll is in letters or runes");
		}
		if (kind == ItemKind::Quest) {
			item.text = r.id("text");
			item.lies = r.id("lies");
		}
		if (kind == ItemKind::Misc) {
			readUse(r, item);
			item.lies = r.id("lies");
		}
		if (kind == ItemKind::Reagent) {
			item.plant = r.id("plant");
			item.power = r.integer("power", 0, 1000, 1);
		}
		if (kind == ItemKind::Potion) {
			item.potion = static_cast<PotionEffect>(r.choice("effect", POTION_EFFECT_NAMES, 0));
			item.potionAmount = r.integer("amount", 0, 10000, 0);
			item.perPower = r.integer("per_power", 0, 100, 0);
			item.power = r.integer("power", 0, 1000, 0);
			item.says = r.text("says");
			const int coat = r.choice("coat", DAMAGE_TYPE_NAMES, -1); // an oil's (plan weapon-oils)
			item.coatDamage = r.integer("coat_damage", 0, 1000, 0);
			item.coatPerPower = r.integer("coat_per_power", 0, 100, 0);
			if (coat >= 0)
				item.coat = static_cast<DamageType>(coat);
			item.coatDrain = r.flag("coat_drain");
			const int resist = r.choice("resist", DAMAGE_TYPE_NAMES, -1); // plan alchemy-elements
			if (resist >= 0)
				item.resist = static_cast<DamageType>(resist);
			if ((resist >= 0) != (item.potion == PotionEffect::Resist))
				r.error("resist", "a resist potion alone has a damage type it is against");
			const int resist2 = r.choice("resist2", DAMAGE_TYPE_NAMES, -1); // plan alchemy-master
			if (resist2 >= 0)
				item.resistToo = static_cast<DamageType>(resist2);
			if (resist2 >= 0 && (resist < 0 || resist2 == resist))
				r.error("resist2", "a second resistance needs a first, another one");
			constexpr std::array ELEMENTS =
				{DamageType::Fire, DamageType::Air, DamageType::Water, DamageType::Earth, DamageType::Body};
			if (resist >= 0 && !std::ranges::contains(ELEMENTS, item.resist)) // poison: a later plan's
				r.error("resist", "'" + std::string(r.cell("resist")) + "' has no resistance a potion raises");
			if (item.resistToo && !std::ranges::contains(ELEMENTS, *item.resistToo))
				r.error("resist2", "'" + std::string(r.cell("resist2")) + "' has no resistance a potion raises");
			if ((coat >= 0) != (item.coatDamage > 0))
				r.error("coat", "an oil has both a coat (a damage type) and a coat_damage above 0");
			constexpr std::array SIZED = {
				PotionEffect::Heal,
				PotionEffect::Mana,
				PotionEffect::Might,
				PotionEffect::Resist,
				PotionEffect::Attack,
				PotionEffect::Damage,
				PotionEffect::Armour,
				PotionEffect::Regen,
				PotionEffect::RegenMana
			};
			const bool sized = std::ranges::contains(SIZED, item.potion);
			if (sized && item.potionAmount == 0)
				r.error(
					"amount",
					std::string("a ") + POTION_EFFECT_NAMES[std::to_underlying(item.potion)] +
						" needs an amount above 0"
				);
		}
		if (r.rowOk() && ids.add(r, item.id))
			rows.push_back(std::move(item));
	}
	return rows;
}

std::vector<EnchantmentRow> parseEnchantments(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, ENCHANTMENT_COLUMNS, errors);
	std::vector<EnchantmentRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		EnchantmentRow e;
		e.line = row.line;
		e.id = r.id("id");
		e.name = r.text("name");
		e.applies = static_cast<Applies>(r.choice("applies", APPLIES_NAMES, 0));
		e.effect = static_cast<Effect>(r.choice("effect", EFFECT_NAMES, 0));
		e.amount = r.dice("amount");
		std::tie(e.levelMin, e.levelMax) = r.range("levels", 1, MAX_TREASURE_LEVEL, {1, MAX_TREASURE_LEVEL});
		e.priceFactor = r.number("price_factor", 0.f, 100.f, 1.f);
		if (r.rowOk() && weaponOnly(e.effect) && e.applies != Applies::Weapon)
			r.error("applies", std::string(EFFECT_NAMES[std::to_underlying(e.effect)]) + " is a weapon's alone");
		if (r.rowOk() && ids.add(r, e.id))
			rows.push_back(std::move(e));
	}
	return rows;
}

namespace {

// The weekdays of a coach (plan coach-schedules), digits 1 (First Day) to 7, each once, as CoachRoute's bits; 0: not
// such a word.
std::uint8_t weekdayBits(std::string_view digits) {
	unsigned bits = 0;
	for (const char d : digits) {
		if (d < '1' || d - '1' >= static_cast<int>(std::size(WEEKDAY_IDS)))
			return 0;
		const unsigned bit = 1U << static_cast<unsigned>(d - '1');
		if ((bits & bit) != 0)
			return 0;
		bits |= bit;
	}
	return static_cast<std::uint8_t>(bits);
}

// A `coach` cell (plan coach): `REGION STABLE DAYS GOLD WEEKDAYS`, several apart by `;`, one a day at most (plan
// coach-schedules).
std::vector<CoachRoute> readCoaches(TsvReader& r) {
	unsigned taken = 0;
	std::vector<CoachRoute> routes;
	std::istringstream cell{std::string(r.cell("coach"))};
	for (std::string part; std::getline(cell, part, ';');) {
		std::istringstream words(part);
		CoachRoute route;
		std::string word, rest, weekdays;
		const bool plain = static_cast<bool>(
			words >> route.region >> route.stable >> route.days >> route.gold >> weekdays
		);
		route.weekdays = weekdayBits(weekdays);
		// plan travel-locks: `needs QUEST` after the fare
		const bool tail = !(words >> word) || (word == "needs" && words >> route.needs && !(words >> rest));
		if (!plain || !tail || route.days < 1 || route.gold < 0 || route.weekdays == 0) {
			r.error(
				"coach",
				"'" + part +
					"' is not REGION STABLE DAYS GOLD WEEKDAYS [needs QUEST] (1 day or more, 0 gold or more, weekdays "
					"1 to 7, each once)"
			);
			return {};
		}
		if ((taken & route.weekdays) != 0) {
			r.error("coach", "'" + part + "' shares a weekday with another ride: a stable has one a day");
			return {};
		}
		taken |= route.weekdays;
		routes.push_back(std::move(route));
	}
	return routes;
}

} // namespace

std::vector<BuildingRow> parseBuildings(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, BUILDING_COLUMNS, errors);
	std::vector<BuildingRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		BuildingRow b;
		b.line = row.line;
		b.id = r.id("id");
		b.name = r.text("name");
		b.picture = r.id("picture");
		b.text = r.text("text");
		b.coaches = readCoaches(r);
		b.cure = r.integer("cure", 0, 10000, 0);
		b.heal = r.integer("heal", 0, 10000, 0);
		b.donate = r.integer("donate", 0, 10000, 0);
		b.steam = r.integer("steam", 0, 10000, 0);
		if (r.rowOk() && ids.add(r, b.id))
			rows.push_back(std::move(b));
	}
	for (const BuildingRow& b : rows)
		for (const CoachRoute& c : b.coaches)
			if (findRow(rows, c.stable) == nullptr)
				errors.add(b.line, "coach: unknown building '" + c.stable + "'");
	return rows;
}

std::vector<MonthRow> parseMonths(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, MONTH_COLUMNS, errors);
	std::vector<MonthRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		MonthRow m;
		m.line = row.line;
		m.id = r.id("id");
		m.lithuanian = r.text("lithuanian");
		m.name = r.text("name");
		if (!r.rowOk())
			continue;
		if (rows.size() >= std::size(MONTH_IDS) || m.id != MONTH_IDS[rows.size()]) {
			r.error(
				"id",
				rows.size() < std::size(MONTH_IDS)
					? std::format("'{}': the month here is '{}'", m.id, MONTH_IDS[rows.size()])
					: "a thirteenth month"
			);
			continue;
		}
		rows.push_back(std::move(m));
	}
	if (r.headerOk() && rows.size() != std::size(MONTH_IDS) && errors.empty())
		errors.addFile(std::format("{} months, the year has {}", rows.size(), std::size(MONTH_IDS)));
	return rows;
}

std::vector<FactionRow> parseFactions(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, FACTION_COLUMNS, errors);
	std::vector<FactionRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		FactionRow f{r.id("id"), r.text("name"), row.line};
		if (r.rowOk() && std::ranges::contains(rows, f.id, &FactionRow::id))
			r.error("id", "'" + f.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(f));
	}
	return rows;
}

std::vector<TrapRow> parseTraps(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, TRAP_COLUMNS, errors);
	std::vector<TrapRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		TrapRow t{.id = r.id("id"), .name = r.text("name"), .inChest = r.text("in_chest"), .line = row.line};
		t.type = static_cast<DamageType>(std::max(r.choice("type", DAMAGE_TYPE_NAMES, 0), 0));
		t.damage = r.dice("damage");
		constexpr std::array<const char*, 2> HITS = {"opener", "party"};
		t.party = r.choice("hits", HITS, 0) == 1;
		if (const int condition = r.choice("condition", CONDITION_NAMES, -1); condition > 0)
			t.condition = static_cast<Condition>(condition);
		if (r.rowOk() && std::ranges::contains(rows, t.id, &TrapRow::id))
			r.error("id", "'" + t.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(t));
	}
	return rows;
}

std::vector<PlotBuildingRow> parsePlotBuildings(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, PLOT_COLUMNS, errors);
	std::vector<PlotBuildingRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		PlotBuildingRow p{
			.building = r.id("building"),
			.built = r.id("built"),
			.burnt = r.text("burnt"),
			.scaffold = r.id("scaffold"),
			.line = row.line
		};
		if (p.burnt.empty())
			p.burnt = PLOT_BURNT;
		else if (p.burnt == PLOT_NEVER)
			p.burnt.clear();
		if (p.scaffold.empty())
			p.scaffold = PLOT_SCAFFOLD;
		p.days = r.integer("days", 1, 1000, 1);
		p.door = r.number("door", 0.f, 100.f, 0.f);
		if (r.rowOk() && std::ranges::contains(rows, p.building, &PlotBuildingRow::building))
			r.error("building", "'" + p.building + "' again");
		if (r.rowOk())
			rows.push_back(std::move(p));
	}
	return rows;
}

HourSteps parseMonsterHours(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, MONSTER_HOUR_COLUMNS, errors);
	HourSteps steps;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		const std::string id = r.id("id");
		const bool stronger = id == "stronger";
		if (!stronger && id != "weaker")
			r.error("id", "'" + id + "' is not stronger or weaker");
		// A step goes one way: the stronger's up, the weaker's down.
		const int lo = stronger ? 0 : -90, hi = stronger ? 200 : 0;
		const HourStep step{
			r.integer("sight", lo, hi, 0),
			r.integer("attack", lo, hi, 0),
			r.integer("damage", lo, hi, 0)
		};
		if (r.rowOk() && ids.add(r, id))
			(stronger ? steps.stronger : steps.weaker) = step;
	}
	if (r.headerOk() && tsv.rows.size() < 2)
		errors.addFile("needs its rows stronger and weaker");
	return steps;
}

std::vector<WeekdayRow> parseWeekdays(std::string_view text, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, WEEKDAY_COLUMNS, errors);
	std::vector<WeekdayRow> rows;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		WeekdayRow d;
		d.line = row.line;
		d.id = r.id("id");
		d.lithuanian = r.text("lithuanian");
		d.name = r.text("name");
		if (!r.rowOk())
			continue;
		if (rows.size() >= std::size(WEEKDAY_IDS) || d.id != WEEKDAY_IDS[rows.size()]) {
			r.error(
				"id",
				rows.size() < std::size(WEEKDAY_IDS)
					? std::format("'{}': the day here is '{}'", d.id, WEEKDAY_IDS[rows.size()])
					: "an eighth day"
			);
			continue;
		}
		rows.push_back(std::move(d));
	}
	if (r.headerOk() && rows.size() != std::size(WEEKDAY_IDS) && errors.empty())
		errors.addFile(std::format("{} weekdays, the week has {}", rows.size(), std::size(WEEKDAY_IDS)));
	return rows;
}

std::vector<NpcRow> parseNpcs(std::string_view text, const std::vector<BuildingRow>& buildings, MapErrors& errors) {
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, NPC_COLUMNS, errors);
	std::vector<NpcRow> rows;
	IdSet ids;
	for (const TsvRow& row : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(row);
		NpcRow n;
		n.line = row.line;
		n.id = r.id("id");
		n.name = r.text("name");
		n.role = r.text("role");
		n.info = r.text("info");
		n.portrait = r.id("portrait", n.id);
		n.building = r.id("building");
		n.talk = r.id("talk", n.id);
		n.model = r.id("model");
		n.texture = r.id("texture", n.model);
		n.size = r.number("size", 0.3f, 4.f, 1.75f);
		n.facingDeg = r.number("facing", -360.f, 360.f, 0.f);
		n.speed = r.number("speed", 0.1f, 5.f, 1.2f);
		std::istringstream tongues{std::string(r.cell("speaks"))};
		if (std::vector<std::string> words{std::istream_iterator<std::string>(tongues), {}}; !words.empty())
			n.speaks = std::move(words);
		n.fights = r.id("fights", "villager");
		if (!n.building.empty() && findRow(buildings, n.building) == nullptr)
			r.error("building", "unknown building '" + n.building + "' (not in buildings.tsv)");
		std::istringstream moves{std::string(r.cell("moves"))}; // plan fort-steward
		if (std::string more; moves >> n.movesTo) {
			if (!(moves >> n.movesOnce) || moves >> more)
				r.error("moves", "a building and the quest that moves them there");
			else if (n.building.empty() || findRow(buildings, n.movesTo) == nullptr)
				r.error("moves", "from one building of buildings.tsv to another, not '" + n.movesTo + "'");
		}
		if (n.building.empty() && n.model.empty())
			r.error("model", "a walker (no building) needs a model");
		if (r.rowOk() && ids.add(r, n.id))
			rows.push_back(std::move(n));
	}
	return rows;
}

void addItems(Tables& tables, std::vector<ItemRow> rows, MapErrors& errors) {
	for (ItemRow& item : rows) {
		if (const ItemRow* first = tables.item(item.id); first != nullptr) {
			errors.add(
				item.line,
				"id: '" + item.id + "' again (first in " + itemFile(first->kind) + " line " +
					std::to_string(first->line) + ")"
			);
			continue;
		}
		if (!item.plant.empty() && tables.decorRow(item.plant) == nullptr) {
			errors.add(item.line, "plant: '" + item.plant + "' is not in decor.tsv");
			continue;
		}
		if (!item.lies.empty() && tables.decorRow(item.lies) == nullptr) {
			errors.add(item.line, "lies: '" + item.lies + "' is not in decor.tsv");
			continue;
		}
		if (!item.teaches.empty() && tables.spell(item.teaches) == nullptr) { // plan magic-normal-spells
			errors.add(item.line, "teaches: '" + item.teaches + "' is not in spells.tsv");
			continue;
		}
		if (!item.casts.empty() && tables.spell(item.casts) == nullptr) { // plan spell-scrolls
			errors.add(item.line, "spell: '" + item.casts + "' is not in spells.tsv");
			continue;
		}
		if (!item.casts.empty() && item.castRank < tables.spell(item.casts)->rank) { // plan magic-expert
			errors.add(item.line, "rank: '" + item.casts + "' is a spell of a higher rank");
			continue;
		}
		const auto unknown = std::ranges::find_if(item.signs, [&tables](const RuneMark& m) {
			return tables.runeSign(m.id) < 0;
		});
		if (unknown != item.signs.end()) { // plan letters-runes
			errors.add(item.line, "signs: '" + unknown->id + "' is not in rune_signs.tsv");
			continue;
		}
		tables.items.push_back(std::move(item));
	}
}

namespace {

// The file's text; none (with the error) when it cannot be read.
std::optional<std::string> readText(const std::string& path, std::vector<std::string>& errors) {
	std::ifstream in(path);
	if (!in) {
		errors.push_back("cannot read " + path);
		return std::nullopt;
	}
	std::stringstream text;
	text << in.rdbuf();
	return text.str();
}

// Reads one file with `parse(text, errors)`, its errors added to `all`.
template <typename Parse>
std::invoke_result_t<Parse, std::string_view, MapErrors&>
loadFile(const std::string& path, Parse parse, std::vector<std::string>& all) {
	const std::optional<std::string> text = readText(path, all);
	if (!text)
		return {};
	MapErrors errors(path);
	auto rows = parse(*text, errors);
	all.insert(all.end(), errors.all().begin(), errors.all().end());
	return rows;
}

} // namespace

std::string itemPictureFile(const ItemRow& item, const std::string& mediaDir) {
	return Paths::find(mediaDir + "textures/inventory", item.picture + ".png");
}

std::string itemGridPictureFile(const ItemRow& item, const std::string& mediaDir) {
	const std::string folded = Paths::find(mediaDir + "textures/inventory", item.picture + "_folded.png");
	return std::filesystem::is_regular_file(folded) ? folded : itemPictureFile(item, mediaDir);
}

std::optional<Tables>
loadTables(const std::string& dir, std::vector<std::string>& errors, const std::string& textsDir) {
	const size_t before = errors.size();
	Tables tables;
	tables.monsters = loadFile(dir + "/monsters.tsv", parseMonsters, errors);
	const HourSteps hours = loadFile(dir + "/monster_hours.tsv", parseMonsterHours, errors);
	for (MonsterRow& m : tables.monsters) { // plan monster-time-of-day
		m.stronger.step = hours.stronger;
		m.weaker.step = hours.weaker;
	}
	tables.decor = loadFile(dir + "/decor.tsv", parseDecor, errors);
	tables.textures = loadFile(dir + "/textures.tsv", parseTextures, errors);
	tables.enchantments = loadFile(dir + "/enchantments.tsv", parseEnchantments, errors);
	tables.buildings = loadFile(dir + "/buildings.tsv", parseBuildings, errors);
	tables.npcs = loadFile(
		dir + "/npcs.tsv",
		[&tables](std::string_view text, MapErrors& e) { return parseNpcs(text, tables.buildings, e); },
		errors
	);
	tables.months = loadFile(dir + "/months.tsv", parseMonths, errors); // plan calendar
	tables.weekdays = loadFile(dir + "/weekdays.tsv", parseWeekdays, errors); // plan weekdays
	tables.factions = loadFile(dir + "/factions.tsv", parseFactions, errors); // plan reputation
	tables.traps = loadFile(dir + "/traps.tsv", parseTraps, errors); // plan traps-secret-doors
	tables.plotBuildings = loadFile( // plan map-stages, after the buildings and the decor
		dir + "/plot_buildings.tsv",
		[&tables](std::string_view text, MapErrors& e) {
			std::vector<PlotBuildingRow> rows = parsePlotBuildings(text, e);
			checkPlotBuildings(rows, tables, e);
			return rows;
		},
		errors
	);
	tables.spells = loadFile(dir + "/spells.tsv", parseSpells, errors); // plan magic-normal-spells, before the items
	tables.runeSigns = loadFile(dir + "/rune_signs.tsv", parseRuneSigns, errors); // plan letters-runes, too
	for (int k = 0; k < ITEM_KINDS; k++) {
		const auto kind = static_cast<ItemKind>(k);
		const std::string path = dir + "/" + itemFile(kind);
		std::vector<ItemRow> rows = loadFile(
			path,
			[kind](std::string_view text, MapErrors& e) { return parseItems(text, kind, e); },
			errors
		);
		MapErrors fileErrors(path);
		addItems(tables, std::move(rows), fileErrors);
		errors.insert(errors.end(), fileErrors.all().begin(), fileErrors.all().end());
	}
	MapErrors carried(dir + "/monsters.tsv"); // plan forest-wildlife, after the items
	for (const MonsterRow& m : tables.monsters)
		if (!m.carries.empty() && tables.item(m.carries) == nullptr)
			carried.add(m.line, "carries: '" + m.carries + "' is not an item");
	errors.insert(errors.end(), carried.all().begin(), carried.all().end());
	tables.alchemy = loadFile( // plan alchemy-base, after the items
		dir + "/alchemy.tsv",
		[&tables](std::string_view text, MapErrors& e) { return parseAlchemy(text, tables, e); },
		errors
	);
	for (const ItemRow& item : tables.items) // their texts (plan invitation-letter)
		if (!item.text.empty() && !tables.texts.contains(item.text)) {
			const std::string path = Paths::find(textsDir, item.text + ".txt");
			if (!std::filesystem::is_regular_file(path)) {
				errors.push_back(
					std::format("{}:{}: text: no file {}", dir + "/" + itemFile(item.kind), item.line, path)
				);
				continue;
			}
			if (const std::optional<std::string> text = readText(path, errors))
				tables.texts.emplace(item.text, parseText(*text));
		}
	if (errors.size() != before)
		return std::nullopt;
	return tables;
}

namespace {

void needFile(MapErrors& errors, int line, const char* column, const std::string& path) {
	if (!std::filesystem::is_regular_file(path))
		errors.add(line, std::string(column) + ": no file " + path);
}

// A model's clips at path (without the extension): its skinned .glb holding every required clip (plan
// skeletal-models), else a .md3 file per required clip; glbOnly: the .glb, no MD3 (the villagers).
void needClips(MapErrors& errors, int line, const std::string& path, const ClipFiles& files, bool glbOnly = false) {
	if (const std::string glb = path + ".glb"; glbOnly || std::filesystem::exists(glb)) {
		if (!std::filesystem::is_regular_file(glb)) {
			errors.add(line, "model: no file " + glb);
			return;
		}
		SkinnedMesh mesh;
		if (!mesh.Load(glb.c_str()))
			errors.add(line, "model: " + glb + " does not load");
		else
			for (const ClipFile& clip : files)
				if (clip.required && mesh.ClipIndex(SkinClipName(clip.suffix)) < 0)
					errors.add(line, "model: " + glb + " has no clip " + SkinClipName(clip.suffix));
		return;
	}
	for (const ClipFile& clip : files)
		if (clip.required)
			needFile(errors, line, "model", path + clip.suffix + ".md3");
}

void checkPicture(MapErrors& errors, const ItemRow& item, const std::string& mediaDir) {
	needFile(errors, item.line, "picture", itemPictureFile(item, mediaDir));
	const std::string path = itemGridPictureFile(item, mediaDir); // the grid's: a foldable item's folded one
	if (!std::filesystem::is_regular_file(path))
		return;
	int width = 0, height = 0;
	if (!readPngSize(path, width, height)) {
		errors.add(item.line, "picture: cannot read " + path);
		return;
	}
	if (itemCells(width) > MAX_ITEM_CELLS || itemCells(height) > MAX_ITEM_CELLS)
		errors.add(
			item.line,
			"picture: " + path + " is " + std::to_string(width) + " x " + std::to_string(height) + " pixels, over " +
				std::to_string(MAX_ITEM_CELLS) + " cells of " + std::to_string(ITEM_CELL_PIXELS) + " a side"
		);
}

void keep(std::vector<std::string>& all, const MapErrors& errors) {
	all.insert(all.end(), errors.all().begin(), errors.all().end());
}

} // namespace

void checkTableFiles(
	const Tables& tables,
	const std::string& tablesDir,
	const std::string& mediaDir,
	std::vector<std::string>& errors
) {
	MapErrors monsters(tablesDir + "/monsters.tsv");
	for (const MonsterRow& m : tables.monsters) {
		const std::string folder = modelFolder(m.clips);
		needClips(
			monsters,
			m.line,
			Paths::modelStem(mediaDir + "models/" + folder, m.model),
			clipFiles(m.clips),
			m.clips == ClipSet::Villager
		);
		needFile(monsters, m.line, "texture", Paths::find(mediaDir + "textures/" + folder, m.texture + ".png"));
		if (!m.missile.empty()) {
			needFile(monsters, m.line, "missile", Paths::find(mediaDir + "models/items", m.missile + ".md3"));
			needFile(monsters, m.line, "missile", Paths::find(mediaDir + "textures/items", m.missile + ".png"));
		}
	}
	keep(errors, monsters);
	MapErrors decor(tablesDir + "/decor.tsv");
	for (const DecorRow& d : tables.decor) {
		needFile(decor, d.line, "model", Paths::find(mediaDir + "models/decor", d.model + ".md3"));
		needFile(decor, d.line, "texture", Paths::find(mediaDir + "textures/decor", d.texture + ".png"));
	}
	keep(errors, decor);
	MapErrors textures(tablesDir + "/textures.tsv");
	for (const TextureRow& t : tables.textures) {
		needFile(textures, t.line, "picture", Paths::find(mediaDir + "textures", t.picture + ".png"));
		needFile(textures, t.line, "picture", Paths::find(mediaDir + "textures", t.picture + "_n.png"));
	}
	keep(errors, textures);
	MapErrors buildings(tablesDir + "/buildings.tsv"); // plan building-screen
	for (const BuildingRow& b : tables.buildings)
		needFile(buildings, b.line, "picture", mediaDir + "textures/interiors/" + b.picture + ".png");
	keep(errors, buildings);
	MapErrors npcs(tablesDir + "/npcs.tsv");
	for (const NpcRow& n : tables.npcs) {
		if (tables.monster(n.fights) == nullptr) // plan village-guards
			npcs.add(n.line, "fights: no monster '" + n.fights + "' in monsters.tsv");
		needFile(npcs, n.line, "portrait", Paths::find(mediaDir + "textures/npcs", n.portrait + ".png"));
		if (!n.model.empty()) {
			needClips(npcs, n.line, Paths::modelStem(mediaDir + "models/villagers", n.model), VILLAGER_CLIPS, true);
			needFile(npcs, n.line, "texture", Paths::find(mediaDir + "textures/villagers", n.texture + ".png"));
		}
	}
	keep(errors, npcs);
	MapErrors spells(tablesDir + "/spells.tsv"); // plan magic-normal-spells
	for (const SpellRow& s : tables.spells)
		needFile(spells, s.line, "icon", Paths::find(mediaDir + "textures/spells", s.icon + ".png"));
	keep(errors, spells);
	for (int k = 0; k < ITEM_KINDS; k++) {
		MapErrors items(tablesDir + "/" + itemFile(static_cast<ItemKind>(k)));
		for (const ItemRow& item : tables.items) {
			if (std::to_underlying(item.kind) != k)
				continue;
			checkPicture(items, item, mediaDir);
			if (!item.model.empty()) {
				needFile(items, item.line, "model", Paths::find(mediaDir + "models/items", item.model + ".md3"));
				needFile(items, item.line, "texture", Paths::find(mediaDir + "textures/items", item.texture + ".png"));
			}
		}
		keep(errors, items);
	}
	// The signs' pictures (plans letters-runes, baltic-folk-signs): a file of RUNE_SIGN_PIXELS a side per row, and a
	// row per file.
	if (tables.runeSigns.empty())
		return;
	MapErrors signs(tablesDir + "/rune_signs.tsv");
	const std::string folder = mediaDir + RUNE_SIGNS_FOLDER;
	for (const RuneSignRow& sign : tables.runeSigns) {
		const std::string path = folder + "/" + sign.id + ".png";
		int width = 0, height = 0;
		if (!readPngSize(path, width, height))
			signs.add(sign.line, "no file " + path + " (tools/textures/runes.py)");
		else if (width != RUNE_SIGN_PIXELS || height != RUNE_SIGN_PIXELS)
			signs.add(
				sign.line,
				std::format("{} is {} x {}, not {} x {}", path, width, height, RUNE_SIGN_PIXELS, RUNE_SIGN_PIXELS)
			);
	}
	std::set<std::string> orphans; // sorted: the same order on every file system
	std::error_code error;
	for (const auto& entry : std::filesystem::directory_iterator(folder, error))
		if (const std::filesystem::path& file = entry.path();
			file.extension() == ".png" && tables.runeSign(file.stem().string()) < 0)
			orphans.insert(file.string());
	for (const std::string& file : orphans)
		signs.add(tables.runeSigns.back().line, "no row for " + file + " (an id per sign file)");
	keep(errors, signs);
}
