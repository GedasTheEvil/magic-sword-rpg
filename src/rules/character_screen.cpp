#include "character_screen.h"
#include "reading.h"
#include "scrolls.h"
#include "alchemy.h"
#include "magic.h"
#include "quests.h"
#include "awards.h"
#include "bounties.h"
#include "../world/png_grid.h"
#include "../core/paths.h"
#include "weapon_oils.h"
#include "weapon_ranks.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tsv.h"
#include "class_row.h"
#include "party_path.h"
#include "party_tables.h"
#include "../world/tables.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <ranges>
#include <string_view>
#include <utility>

namespace {

using ui::Rect;

constexpr Rect PAGE =
	{3.f, 28.f, 154.f, 70.f}; // the content, above the message line, on the screen's ground (screenArea)
constexpr float PAD = 3.f; // the page's frame to its parts
constexpr float CELL = 6.2f;
constexpr float BUTTON_H = 6.2f, BUTTON_GAP = 1.6f;
constexpr float TITLE_H = 4.2f;

// The positions a ring can go to.
constexpr int FIRST_RING = static_cast<int>(Slot::Ring);

// A weapon's way from the right fist to the left (plan weapon-armour-ranks), and the line between the hands a dropped
// one is told by.
constexpr int OFF_HAND_X = 150, OFF_HAND_Y = -39;
constexpr float HANDS_MIDDLE = 285.f;

// The doll positions back to front (dollLayers); the figure goes after the ones on its back, its fist after the main
// hand's.
constexpr std::array<Slot, 11> DOLL_ORDER = {
	Slot::Cloak,
	Slot::Ranged,
	Slot::Body,
	Slot::Feet,
	Slot::Hands,
	Slot::Belt,
	Slot::Neck,
	Slot::Head,
	Slot::OffHand,
	Slot::MainHand,
	Slot::Ring,
};

// The slots' places on the doll's picture (pixels, y down), where an item with no doll_offset is centred: the
// figure's joints as tools/blender/models/paper_doll.py poses them (it prints them: the right fist at 210 338, the
// left 360 299).
constexpr std::array<std::pair<int, int>, static_cast<size_t>(Slot::Ring)> ANCHORS = {{
	{204, 309}, // main hand: the right fist
	{339, 285}, // off hand: the left fist
	{420, 200}, // ranged: over the left shoulder
	{295, 95}, // head
	{304, 240}, // body
	{304, 300}, // cloak
	{304, 316}, // belt
	{204, 316}, // hands: the right fist
	{304, 595}, // feet
	{304, 205}, // neck
}};
// The rings: a column up the panel's right edge, a picture's side apart.
constexpr int RING_X = DOLL_PICTURE_W - 40, RING_Y = 600, RING_STEP = ITEM_CELL_PIXELS + 4;

} // namespace

CharacterScreenLayout characterScreen(CharacterPage shown) {
	CharacterScreenLayout l;
	l.shown = shown;
	l.page = PAGE;
	l.cell = CELL;
	const float left = PAGE.x + PAD, bottom = PAGE.y + PAD, top = PAGE.y + PAGE.h - PAD;
	const float gridW = CELL * GRID_WIDTH, gridH = CELL * GRID_HEIGHT;
	l.grid = {left, top - gridH, gridW, gridH};
	const auto count = static_cast<float>(l.buttons.size());
	const float buttonW = (gridW - (count - 1) * BUTTON_GAP) / count;
	for (size_t b = 0; b < l.buttons.size(); b++)
		l.buttons[b] = {left + static_cast<float>(b) * (buttonW + BUTTON_GAP), bottom, buttonW, BUTTON_H};
	const float px = l.pixel();
	const float dollW = DOLL_PICTURE_W * px, dollH = DOLL_PICTURE_H * px;
	l.doll = {PAGE.x + PAGE.w - PAD - dollW, (bottom + top - dollH) / 2, dollW, dollH};
	l.title = {l.doll.x + 2.f, l.doll.y + l.doll.h - TITLE_H - 0.6f, l.doll.w - 4.f, TITLE_H};
	return l;
}

std::optional<std::pair<int, int>> gridCellAt(const CharacterScreenLayout& layout, float x, float y) {
	return layout.shown == CharacterPage::Inventory ? gridCellAt(layout.grid, layout.cell, x, y) : std::nullopt;
}

std::optional<std::pair<int, int>> gridCellAt(const Rect& g, float cell, float x, float y) {
	if (!g.contains(x, y))
		return std::nullopt;
	const int cx = std::clamp(static_cast<int>(std::floor((x - g.x) / cell)), 0, GRID_WIDTH - 1);
	const int cy = std::clamp(static_cast<int>(std::floor((g.y + g.h - y) / cell)), 0, GRID_HEIGHT - 1);
	return std::pair{cx, cy};
}

Rect gridRect(const CharacterScreenLayout& layout, int x, int y, ItemCells cells) {
	return gridRect(layout.grid, layout.cell, x, y, cells);
}

Rect gridRect(const Rect& g, float cell, int x, int y, ItemCells cells) {
	const float w = static_cast<float>(cells.w) * cell, h = static_cast<float>(cells.h) * cell;
	return {g.x + static_cast<float>(x) * cell, g.y + g.h - static_cast<float>(y) * cell - h, w, h};
}

std::optional<ScreenButton> buttonAt(const CharacterScreenLayout& layout, float x, float y) {
	for (size_t b = 0; b < layout.buttons.size(); b++)
		if (layout.buttons[b].contains(x, y))
			return static_cast<ScreenButton>(b);
	return std::nullopt;
}

// --- The Stats page ---

namespace {

// The rows of each panel, first and last (StatRow order): the left column, then the right one.
constexpr std::array<std::pair<StatRow, StatRow>, STAT_PANELS> PANEL_ROWS = {{
	{StatRow::Might, StatRow::Speed},
	{StatRow::Health, StatRow::ArmourClass},
	{StatRow::Condition, StatRow::Reputation},
	{StatRow::Age, StatRow::Experience},
	{StatRow::Attack, StatRow::ShootDamage},
	{StatRow::Fire, StatRow::Body},
}};
constexpr float STAT_HEADER_H = 5.f, STAT_GAP = 1.4f, STAT_LINE = 3.15f, STAT_PAD = 0.9f;
constexpr float STAT_LINE_FLAT = 2.94f; // one line more in the right column (plan light-path-resistances)
constexpr int FLAT_ROWS = STAT_ROWS - static_cast<int>(FIRST_FLAT);

} // namespace

StatsPageLayout statsPage(const CharacterScreenLayout& layout, bool flat) {
	StatsPageLayout p;
	const Rect& area = layout.grid;
	const float top = area.y + area.h;
	p.header = {area.x, top - STAT_HEADER_H, area.w, STAT_HEADER_H};
	const float line = flat ? STAT_LINE_FLAT : STAT_LINE;
	const float columnW = (area.w - STAT_GAP) / 2;
	for (size_t column = 0; column < 2; column++) {
		const float x = area.x + static_cast<float>(column) * (columnW + STAT_GAP);
		float y = p.header.y - STAT_GAP; // the next panel's top
		for (size_t i = column * 3; i < column * 3 + 3; i++) {
			const auto [first, last] = PANEL_ROWS[i];
			const int count = static_cast<int>(last) - static_cast<int>(first) + 1;
			const bool more = flat && last == StatRow::Body;
			const float h = static_cast<float>(count + (more ? 1 : 0)) * line + 2 * STAT_PAD;
			p.panels[i] = {x, y - h, columnW, h};
			for (int r = 0; r < count; r++)
				p.rows[static_cast<size_t>(first) + static_cast<size_t>(r)] =
					{x + STAT_PAD, y - STAT_PAD - static_cast<float>(r + 1) * line, columnW - 2 * STAT_PAD, line};
			if (more)
				for (int k = 0; k < FLAT_ROWS; k++) {
					const float w = (columnW - 2 * STAT_PAD) / static_cast<float>(FLAT_ROWS);
					p.rows[static_cast<size_t>(FIRST_FLAT) + static_cast<size_t>(k)] =
						{x + STAT_PAD + static_cast<float>(k) * w, y - h + STAT_PAD, w, line};
				}
			y -= h + STAT_GAP;
		}
	}
	return p;
}

std::optional<StatRow> statRowAt(const StatsPageLayout& page, float x, float y) {
	for (size_t r = 0; r < page.rows.size(); r++)
		if (page.rows[r].contains(x, y))
			return static_cast<StatRow>(r);
	return std::nullopt;
}

// --- The Skills page ---

ScreenButton pageButton(CharacterPage page) {
	switch (page) {
	case CharacterPage::Stats:
		return ScreenButton::Stats;
	case CharacterPage::Skills:
		return ScreenButton::Skills;
	case CharacterPage::Awards:
		return ScreenButton::Awards;
	case CharacterPage::Inventory:
		break;
	}
	return ScreenButton::Inventory;
}

std::optional<CharacterPage> buttonPage(ScreenButton button) {
	switch (button) {
	case ScreenButton::Stats:
		return CharacterPage::Stats;
	case ScreenButton::Skills:
		return CharacterPage::Skills;
	case ScreenButton::Inventory:
		return CharacterPage::Inventory;
	case ScreenButton::Awards:
		return CharacterPage::Awards;
	case ScreenButton::Exit:
		break;
	}
	return std::nullopt;
}

namespace {

// The groups of each panel, top down (MM6's columns).
constexpr std::array<std::array<SkillGroup, 2>, 2> PANEL_GROUPS = {{
	{SkillGroup::Weapon, SkillGroup::Magic},
	{SkillGroup::Armour, SkillGroup::Misc},
}};
constexpr float SKILL_HEADING_GAP = 0.8f; // above a heading that follows rows

} // namespace

SkillsPageLayout skillsPage(const CharacterScreenLayout& layout, const PartyTables& tables, const Character& c) {
	SkillsPageLayout p;
	const Rect& area = layout.grid;
	const float top = area.y + area.h;
	p.header = {area.x, top - STAT_HEADER_H, area.w, STAT_HEADER_H};
	const float columnW = (area.w - STAT_GAP) / 2;
	const float panelTop = p.header.y - STAT_GAP;
	const float panelH = panelTop - area.y;
	size_t heading = 0;
	for (size_t column = 0; column < 2; column++) {
		const float x = area.x + static_cast<float>(column) * (columnW + STAT_GAP);
		p.panels[column] = {x, area.y, columnW, panelH};
		// The known skills of each group, in the table's order.
		std::array<std::vector<Skill>, 2> known;
		for (size_t g = 0; g < 2; g++)
			for (int s = 1; s < SKILLS; s++)
				if (const auto skill = static_cast<Skill>(s);
					tables.skill(skill).group == PANEL_GROUPS[column][g] && c.skill(skill).level > 0)
					known[g].push_back(skill);
		// A line each heading and row; shrunk when they would not fit.
		const auto lines = static_cast<float>(2 + known[0].size() + known[1].size());
		const float space = panelH - 2 * STAT_PAD - SKILL_HEADING_GAP;
		const float line = std::min(STAT_LINE, space / lines);
		float y = panelTop - STAT_PAD; // the next line's top
		for (size_t g = 0; g < 2; g++) {
			if (g > 0)
				y -= SKILL_HEADING_GAP;
			const Rect lineRect = {x + STAT_PAD, y - line, columnW - 2 * STAT_PAD, line};
			p.headings[heading++] = {PANEL_GROUPS[column][g], lineRect};
			y -= line;
			for (const Skill skill : known[g]) {
				p.rows.push_back({skill, {x + STAT_PAD, y - line, columnW - 2 * STAT_PAD, line}});
				y -= line;
			}
		}
	}
	return p;
}

std::optional<Skill> skillRowAt(const SkillsPageLayout& page, float x, float y) {
	for (const SkillPageRow& row : page.rows)
		if (row.rect.contains(x, y))
			return row.skill;
	return std::nullopt;
}

// --- The Awards page ---

AwardsPageLayout awardsPage(
	const CharacterScreenLayout& layout,
	const PartyTables& tables,
	const Party& party,
	int member,
	int scroll,
	const AwardSplit& split,
	const std::vector<std::string>& bounties
) {
	AwardsPageLayout p;
	const Rect& area = layout.grid;
	const float top = area.y + area.h;
	p.header = {area.x, top - STAT_HEADER_H, area.w, STAT_HEADER_H};
	p.panel = {area.x, area.y, area.w, p.header.y - STAT_GAP - area.y};
	// Every line: the quest log, then a heading where the kind changes, then the rows.
	std::vector<AwardLine> all;
	// The line, with one more for each part its text does not fit in; the right edge is the scroll marks'.
	const float width = p.panel.w - 2 * STAT_PAD - AWARD_INDENT - AWARD_MORE_INDENT - 3.f;
	const auto add = [&](AwardLine line, const std::string& text) {
		std::vector<std::string> parts = split ? split(text, width) : std::vector{text};
		if (parts.empty())
			parts.push_back(text);
		for (std::string& part : parts) {
			line.text = std::move(part);
			all.push_back(line);
			line.more = true;
		}
	};
	for (const QuestRow* q : currentQuests(tables, party)) {
		if (all.empty())
			all.push_back({.current = true});
		add({.quest = q, .current = true}, questLogLine(party, *q));
	}
	for (const std::string& bounty : bounties) { // plan monthly-bounties
		if (all.empty())
			all.push_back({.current = true});
		add({.current = true, .bounty = true}, bounty);
	}
	if (!party.followers.empty()) { // plan hirelings
		if (all.empty())
			all.push_back({.current = true});
		all.push_back({.following = true, .current = true});
	}
	auto addPath = [&, added = false](AwardKind before) mutable { // plan path-choice
		if (added || party.path == Path::None || before < AwardKind::Promotion)
			return;
		added = true;
		all.push_back({.kind = AwardKind::Promotion});
		add({.kind = AwardKind::Promotion, .path = party.path}, pathTitle(party.path));
	};
	for (const AwardRow* row : awardsOf(tables, party, member)) {
		addPath(row->kind);
		if (all.empty() || all.back().current || all.back().kind != row->kind)
			all.push_back({nullptr, row->kind, {}});
		add({row, row->kind, {}}, awardText(tables, party.members[static_cast<size_t>(member)], *row));
	}
	addPath(AwardKind::Quest);
	if (const std::string sum = bountiesCollected(party); !sum.empty()) {
		if (all.empty() || all.back().current || all.back().kind != AwardKind::Quest)
			all.push_back({.kind = AwardKind::Quest});
		add({.bounty = true}, sum);
	}
	p.empty = all.empty();
	const int fits = std::max(1, static_cast<int>((p.panel.h - 2 * STAT_PAD) / STAT_LINE));
	p.maxScroll = std::max(0, static_cast<int>(all.size()) - fits);
	p.scroll = std::clamp(scroll, 0, p.maxScroll);
	float y = p.panel.y + p.panel.h - STAT_PAD; // the next line's top
	for (size_t i = static_cast<size_t>(p.scroll); i < all.size() && static_cast<int>(i) < p.scroll + fits; i++) {
		AwardLine line = all[i];
		line.rect = {p.panel.x + STAT_PAD, y - STAT_LINE, p.panel.w - 2 * STAT_PAD, STAT_LINE};
		p.lines.push_back(line);
		y -= STAT_LINE;
	}
	return p;
}

const AwardLine* awardLineAt(const AwardsPageLayout& page, float x, float y) {
	for (const AwardLine& line : page.lines)
		if (line.isRow() && line.rect.contains(x, y))
			return &line;
	return nullptr;
}

const AwardRow* awardAt(const AwardsPageLayout& page, float x, float y) {
	for (const AwardLine& line : page.lines)
		if (line.award != nullptr && line.rect.contains(x, y))
			return line.award;
	return nullptr;
}

std::string skillLevelText(const Character& c, Skill skill) {
	const int level = c.baseSkill(skill).level, bonus = c.skill(skill).level - level;
	return bonus > 0 ? std::format("{} +{}", level, bonus) : std::to_string(level);
}

std::string clickSkill(Character& c, Skill skill) {
	const int cost = skillRaiseCost(c.baseSkill(skill).level);
	switch (raiseSkill(c, skill)) {
	case RaiseCheck::Ok:
		return {};
	case RaiseCheck::NotKnown:
		return std::format("{} does not know it", c.name);
	case RaiseCheck::Points:
		break;
	}
	return std::format("Needs {} skill point{}", cost, cost == 1 ? "" : "s");
}

std::string skillText(const SkillRow& row) {
	std::string text = row.name + "\n" + row.text;
	for (const std::string_view rank : {" Expert: ", " Master: ", " Grandmaster: "})
		if (const size_t at = text.find(rank); at != std::string::npos)
			text[at] = '\n';
	return text;
}

std::string skillInfo(const PartyTables& tables, const Character& c, Skill skill) {
	const SkillRow& row = tables.skill(skill);
	const SkillLevel& known = c.baseSkill(skill);
	const auto rankName = [&](Rank r) { return tables.rankName[static_cast<size_t>(r)]; };
	std::string text = std::format("{}\nLevel {}, {}", skillText(row), skillLevelText(c, skill), rankName(known.rank));
	const ClassRow* classRow = tables.classRow(c.classId);
	const std::optional<Rank> max = classRow != nullptr ? classRow->maxRank[static_cast<size_t>(skill)]
														: std::optional<Rank>{};
	if (known.rank != Rank::Grandmaster) {
		const auto next = static_cast<Rank>(std::to_underlying(known.rank) + 1);
		text += std::format("\nNext rank: {} at level {}", rankName(next), tables.rankLevel[static_cast<size_t>(next)]);
	}
	if (classRow != nullptr)
		text += std::format(
			"\n{}'s highest rank: {}",
			className(*classRow, c.sex),
			max ? rankName(*max) : std::string("no rank")
		);
	const int cost = skillRaiseCost(known.level);
	text += std::format("\nNext level: {} skill point{}", cost, cost == 1 ? "" : "s");
	return text;
}

// --- The item pictures ---

const AlphaMask& ItemPictures::mask(const ItemRow& item) {
	auto [it, added] = masks_.try_emplace(item.picture);
	if (added) {
		PngGrid<std::uint8_t> png = readPngAlpha(itemPictureFile(item, mediaDir_));
		it->second = {png.width, png.height, std::move(png.cells)};
	}
	return it->second;
}

ItemCells ItemPictures::cells(const ItemRow& item) {
	auto [it, added] = folded_.try_emplace(item.picture);
	if (added && itemGridPictureFile(item, mediaDir_) != itemPictureFile(item, mediaDir_))
		it->second = itemCellsOf(item, mediaDir_);
	return it->second ? *it->second : dollCells(item);
}

ItemCells ItemPictures::dollCells(const ItemRow& item) {
	const AlphaMask& m = mask(item);
	return {std::max(1, itemCells(m.width)), std::max(1, itemCells(m.height))};
}

bool ItemPictures::covers(const ItemRow& item, int x, int y) {
	const AlphaMask& m = mask(item);
	if (x < 0 || y < 0 || x >= m.width || y >= m.height)
		return false;
	return m.alpha[static_cast<size_t>(y) * static_cast<size_t>(m.width) + static_cast<size_t>(x)] >= 128;
}

// --- The paper doll ---

std::pair<int, int> dollAnchor(int position) {
	if (position >= FIRST_RING)
		return {RING_X, RING_Y - (position - FIRST_RING) * RING_STEP};
	return ANCHORS[static_cast<size_t>(position)];
}

namespace {

Rect onCanvas(const CharacterScreenLayout& layout, int x, int y, int w, int h) {
	const float px = layout.pixel();
	const Rect& d = layout.doll;
	return {
		d.x + static_cast<float>(x) * px,
		d.y + d.h - static_cast<float>(y + h) * px,
		static_cast<float>(w) * px,
		static_cast<float>(h) * px
	};
}

DollLayer whole(const CharacterScreenLayout& layout, DollPart part) {
	DollLayer l{.part = part};
	l.rect = onCanvas(layout, 0, 0, l.w, l.h);
	return l;
}

} // namespace

std::vector<DollLayer>
dollLayers(const CharacterScreenLayout& layout, const Tables& tables, const Character& c, ItemPictures& pictures) {
	std::vector<DollLayer> layers;
	const auto add = [&](int position) {
		const Item& on = c.doll[static_cast<size_t>(position)];
		const ItemRow* row = on.empty() ? nullptr : tables.item(on.id);
		if (row == nullptr)
			return;
		const ItemCells cells = pictures.dollCells(*row);
		DollLayer l{.position = position, .w = cells.w * ITEM_CELL_PIXELS, .h = cells.h * ITEM_CELL_PIXELS};
		const bool offHand = position == static_cast<int>(Slot::OffHand) && row->slot != Slot::OffHand;
		if (row->dollPlaced) {
			l.x = row->dollX + (offHand ? OFF_HAND_X : 0); // a second weapon: its grip from the right fist to the left
			l.y = row->dollY + (offHand ? OFF_HAND_Y : 0);
		} else {
			const auto [ax, ay] = dollAnchor(position);
			l.x = ax - l.w / 2;
			l.y = ay - l.h / 2;
		}
		l.rect = onCanvas(layout, l.x, l.y, l.w, l.h);
		layers.push_back(l);
		if (position == static_cast<int>(Slot::MainHand))
			layers.push_back(whole(layout, DollPart::Fist));
	};
	for (const Slot s : DOLL_ORDER) {
		if (s == Slot::Body)
			layers.push_back(whole(layout, DollPart::Figure));
		if (s == Slot::Ring)
			for (int r = 0; r < RING_SLOTS; r++)
				add(FIRST_RING + r);
		else
			add(static_cast<int>(s));
	}
	return layers;
}

int dollItemAt(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& c,
	ItemPictures& pictures,
	float x,
	float y
) {
	if (!layout.doll.contains(x, y))
		return -1;
	const std::vector<DollLayer> layers = dollLayers(layout, tables, c, pictures);
	const float px = layout.pixel();
	for (const DollLayer& l : std::ranges::reverse_view(layers)) {
		if (l.part != DollPart::Item || !l.rect.contains(x, y))
			continue;
		const auto lx = static_cast<int>(std::floor((x - l.rect.x) / px));
		const auto ly = static_cast<int>(std::floor((l.rect.y + l.rect.h - y) / px));
		const ItemRow* row = tables.item(c.doll[static_cast<size_t>(l.position)].id);
		if (row != nullptr && pictures.covers(*row, lx, ly))
			return l.position;
	}
	return -1;
}

// --- Drag and drop ---

HeldItem heldFrom(const PlacedItem& placed, int member, int x, int y) {
	return {placed.item, placed.cells, x - placed.x, y - placed.y, member, std::pair{placed.x, placed.y}, -1};
}

std::optional<HeldItem> pickUp(
	const Tables& tables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y)) {
		std::optional<PlacedItem> placed = c.inventory.take(cell->first, cell->second);
		if (!placed)
			return std::nullopt;
		return heldFrom(*placed, member, cell->first, cell->second);
	}
	const int position = dollItemAt(layout, tables, c, pictures, x, y);
	if (position < 0)
		return std::nullopt;
	// The cell of its picture under the pointer: the pointer keeps it while it is dragged.
	int grabX = 0, grabY = 0;
	for (const DollLayer& l : dollLayers(layout, tables, c, pictures))
		if (l.part == DollPart::Item && l.position == position) {
			grabX = static_cast<int>((x - l.rect.x) / layout.cell);
			grabY = static_cast<int>((l.rect.y + l.rect.h - y) / layout.cell);
		}
	Item item = unequip(tables, c, position);
	const ItemRow* row = tables.item(item.id);
	const ItemCells cells = row != nullptr ? pictures.cells(*row) : ItemCells{};
	return HeldItem{
		std::move(item),
		cells,
		std::clamp(grabX, 0, cells.w - 1),
		std::clamp(grabY, 0, cells.h - 1),
		member,
		std::nullopt,
		position
	};
}

bool offHandFree(const Tables& tables, const Character& c, const ItemRow& item) {
	const ItemRow* main = tables.item(c.doll[static_cast<size_t>(Slot::MainHand)].id);
	return main != nullptr && !takesSlot(c, *main, Slot::OffHand) && offHandWeapon(c, item);
}

int dollPositionFor(const Tables& tables, const Character& c, const ItemRow& item) {
	if (!item.slot)
		return -1;
	if (offHandFree(tables, c, item) && c.doll[static_cast<size_t>(Slot::OffHand)].empty())
		return static_cast<int>(Slot::OffHand);
	if (*item.slot != Slot::Ring)
		return static_cast<int>(*item.slot);
	for (int p = FIRST_RING; p < DOLL_POSITIONS; p++)
		if (coveredBy(tables, c, p) < 0)
			return p;
	return FIRST_RING;
}

DropTarget dropTarget(
	const CharacterScreenLayout& layout,
	const Tables& tables,
	const Character& shown,
	const HeldItem& held,
	float x,
	float y,
	int portrait,
	ItemPictures* pictures
) {
	if (portrait >= 0)
		return {.on = DropOn::Portrait, .member = portrait};
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y)) {
		const PlacedItem* under = shown.inventory.at(cell->first, cell->second);
		const ItemRow* heldRow = tables.item(held.item.id);
		const ItemRow* underRow = under != nullptr ? tables.item(under->item.id) : nullptr;
		if (heldRow != nullptr && underRow != nullptr && mixable(*heldRow, *underRow))
			return {.on = DropOn::Mix, .x = cell->first, .y = cell->second};
		if (heldRow != nullptr && underRow != nullptr && (oils(*heldRow, *underRow) || hardens(*heldRow, *underRow)))
			return {.on = DropOn::Oil, .x = cell->first, .y = cell->second};
		return {.on = DropOn::Grid, .x = cell->first - held.grabX, .y = cell->second - held.grabY};
	}
	if (layout.doll.contains(x, y)) {
		const ItemRow* item = tables.item(held.item.id);
		// An oil on a worn weapon's picture (plan weapon-oils); beside it, it is drunk as any potion.
		if (item != nullptr && pictures != nullptr)
			if (const int worn = dollItemAt(layout, tables, shown, *pictures, x, y); worn >= 0) {
				const ItemRow* on = tables.item(shown.doll[static_cast<size_t>(worn)].id);
				if (on != nullptr && (oils(*item, *on) || hardens(*item, *on)))
					return {.on = DropOn::Oil, .position = worn};
			}
		int position = item != nullptr ? dollPositionFor(tables, shown, *item) : -1;
		if (item != nullptr && offHandFree(tables, shown, *item)) // the hand it is dropped nearer to
			position = static_cast<int>(
				x < layout.doll.x + HANDS_MIDDLE * layout.pixel() ? Slot::MainHand : Slot::OffHand
			);
		return {.on = DropOn::Doll, .position = position};
	}
	return {};
}

namespace {

// Puts the item at `cell` if it fits there, else at its first free cell; lost when there is none.
void putNear(Character& c, const Item& item, ItemCells cells, std::optional<std::pair<int, int>> cell) {
	if (cell && c.inventory.place(item, cell->first, cell->second, cells))
		return;
	if (const std::optional<std::pair<int, int>> at = c.inventory.freeCell(cells))
		c.inventory.place(item, at->first, at->second, cells);
}

} // namespace

void putBack(Party& party, const HeldItem& held) {
	Character& c = party.members[static_cast<size_t>(held.member)];
	if (held.cell)
		c.inventory.place(held.item, held.cell->first, held.cell->second, held.cells);
	else if (held.position >= 0 && held.position < DOLL_POSITIONS)
		c.doll[static_cast<size_t>(held.position)] = held.item;
}

std::string swapOn(const Tables& tables, Character& c, const Item& item, int position, ItemPictures& pictures) {
	const ItemRow* row = tables.item(item.id);
	if (row == nullptr)
		return {};
	Character after = c; // changed only when everything fits
	for (const int p : inTheWay(tables, c, *row, position)) {
		const Item off = std::exchange(after.doll[static_cast<size_t>(p)], {});
		const ItemRow* offRow = tables.item(off.id);
		const ItemCells cells = offRow != nullptr ? pictures.cells(*offRow) : ItemCells{};
		const std::optional<std::pair<int, int>> at = after.inventory.freeCell(cells);
		if (!at || !after.inventory.place(off, at->first, at->second, cells))
			return std::format("No room in {}'s pack for the {}", c.name, itemName(tables, off));
	}
	if (equip(tables, after, item, position) != EquipCheck::Ok)
		return std::format("The {} does not go on", itemName(tables, item));
	c = std::move(after);
	return {};
}

bool wornAsMetal(const ItemRow& item) {
	switch (item.kind) {
	case ItemKind::Melee:
		return item.skill != Skill::Staff;
	case ItemKind::Jewellery:
		return true;
	case ItemKind::Armour:
		return item.skill == Skill::MediumArmour || item.skill == Skill::HeavyArmour || item.skill == Skill::Shield ||
			   item.slot == Slot::Head;
	default:
		return false;
	}
}

Dropped drop(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int shown,
	const HeldItem& held,
	const DropTarget& target,
	ItemPictures& pictures,
	Rng& rng,
	double now
) {
	const ItemRow* item = tables.item(held.item.id);
	const std::string name = itemName(tables, held.item);
	std::string refused;
	using Sounds = ActionEvent::Kind;
	const auto worn = [&] { return Dropped{{}, {wornAsMetal(*item) ? Sounds::EquipMetal : Sounds::EquipCloth}}; };
	switch (target.on) {
	case DropOn::Nowhere:
		break;
	case DropOn::Grid:
		if (party.members[static_cast<size_t>(shown)].inventory.place(held.item, target.x, target.y, held.cells))
			return {{}, {Sounds::PutDown}};
		refused = "No room there for the " + name;
		break;
	case DropOn::Mix: {
		Character& c = party.members[static_cast<size_t>(shown)];
		const PlacedItem* under = c.inventory.at(target.x, target.y);
		if (under == nullptr)
			break;
		Brew b = brew(tables, c, held.item, under->item, rng);
		if (b.outcome == BrewOutcome::Refused) {
			refused = std::move(b.text);
			break;
		}
		const std::pair<int, int> cell{under->x, under->y};
		c.inventory.take(target.x, target.y);
		if (b.outcome == BrewOutcome::Exploded)
			return {std::move(b.text), {Sounds::Explode, b.tier ? 1 + static_cast<int>(*b.tier) : 0}};
		putNear(c, b.result, pictures.cells(*tables.item(b.result.id)), cell);
		return {std::move(b.text), {Sounds::Brew}};
	}
	case DropOn::Oil: { // plan weapon-oils
		Character& c = party.members[static_cast<size_t>(shown)];
		PlacedItem* under = target.position < 0 ? c.inventory.at(target.x, target.y) : nullptr;
		if (target.position < 0 && under == nullptr)
			break;
		Item& weapon = under != nullptr ? under->item : c.doll[static_cast<size_t>(target.position)];
		Coating coating = item != nullptr && item->potion == PotionEffect::Harden // plan alchemy-master
							  ? hardenItem(tables, c, weapon, held.item)
							  : coatWeapon(tables, c, weapon, held.item, now);
		if (coating.done)
			return {std::move(coating.text), {}};
		refused = std::move(coating.text);
		break;
	}
	case DropOn::Doll: {
		Character& c = party.members[static_cast<size_t>(shown)];
		if (item == nullptr)
			break;
		if (item->kind == ItemKind::Potion) { // drunk by the shown character, used up (plan inventory-ux)
			Drink d = drink(tables, c, held.item, now);
			if (d.drank && keepsBottle(c)) // where the potion was, if it was in this grid (plan alchemy-base)
				if (const ItemRow* bottle = tables.item(EMPTY_BOTTLE))
					putNear(
						c,
						knownItem(*bottle),
						pictures.cells(*bottle),
						held.member == shown ? held.cell : std::nullopt
					);
			if (d.drank)
				return {std::move(d.text), {Sounds::Drink}};
			refused = std::move(d.text);
			break;
		}
		if (const SpellRow* spell = tables.spell(item->casts)) { // plan spell-scrolls: cast by the game, from the pack
			putBack(party, held);
			const CastCheck check = canCastScroll(partyTables, c, *item, false);
			if (check == CastCheck::Ok)
				return {.text = {}, .event = {}, .scroll = item};
			return {scrollRefusal(partyTables, c, *item, *spell, check), {Sounds::Refused}};
		}
		if (!item->teaches.empty()) { // read: its spell learned, the book or stone used up (plan magic-normal-spells)
			Learn l = learnSpell(tables, partyTables, c, *item);
			if (l.learned)
				return {std::move(l.text), {Sounds::Learn}};
			refused = std::move(l.text);
			break;
		}
		const EquipCheck check = canEquip(tables, c, *item, target.position);
		if (check == EquipCheck::SlotTaken) { // the worn item in the way goes into the grid (plan inventory-ux)
			refused = swapOn(tables, c, held.item, target.position, pictures);
			if (refused.empty())
				return worn();
			break;
		}
		if (equip(tables, c, held.item, target.position) == EquipCheck::Ok)
			return worn();
		refused = equipRefusal(tables, partyTables, c, held.item, target.position, check);
		break;
	}
	case DropOn::Portrait: {
		Character& to = party.members[static_cast<size_t>(target.member)];
		const std::optional<std::pair<int, int>> at = to.inventory.freeCell(held.cells);
		if (at && to.inventory.place(held.item, at->first, at->second, held.cells))
			return {
				target.member == held.member ? std::string{} : std::format("{} to {}", name, to.name),
				{Sounds::PutDown}
			};
		refused = std::format("No room in {}'s pack for the {}", to.name, name);
		break;
	}
	}
	putBack(party, held);
	const Sounds heard = refused.empty() ? Sounds::PutDown : Sounds::Refused;
	return {std::move(refused), {heard}};
}

// --- Texts ---

std::string slotText(Slot slot) {
	std::string text = SLOT_NAMES[static_cast<size_t>(slot)];
	std::ranges::replace(text, '_', ' ');
	return text;
}

std::string equipRefusal(
	const Tables& tables,
	const PartyTables& partyTables,
	const Character& c,
	const Item& held,
	int position,
	EquipCheck check
) {
	const ItemRow* row = tables.item(held.id);
	if (row == nullptr || check == EquipCheck::Ok)
		return {};
	const ItemRow& item = *row;
	const std::string name = itemName(tables, held); // "Unknown ring" until identified
	const auto rankName = [&](Rank r) { return partyTables.rankName[static_cast<size_t>(r)]; };
	switch (check) {
	case EquipCheck::Ok:
		return {};
	case EquipCheck::NotWorn:
		return std::format("{} cannot be worn", name);
	case EquipCheck::WrongSlot:
		return std::format("The {} goes on the {}", name, item.slot ? slotText(*item.slot) : "doll");
	case EquipCheck::SkillMissing:
		return std::format("{} has no {} skill", c.name, partyTables.skill(item.skill).name);
	case EquipCheck::RankTooLow:
		return std::format(
			"The {} needs {} at {}: {} is at {}",
			name,
			partyTables.skill(item.skill).name,
			rankName(item.rank),
			c.name,
			rankName(c.skill(item.skill).rank)
		);
	case EquipCheck::SlotTaken: {
		// The slot whose item is in the way: the one dropped on, else the first one it also covers.
		Slot taken = slotOf(position);
		if (coveredBy(tables, c, position) < 0)
			for (Slot s : item.covers)
				if (s != Slot::Ring && coveredBy(tables, c, static_cast<int>(s)) >= 0) {
					taken = s;
					break;
				}
		return std::format("{}'s {} is taken", c.name, slotText(taken));
	}
	}
	return {};
}

namespace {

// Where a worn item goes, as its info box says it: a part of the body.
std::string wornText(Slot slot) {
	switch (slot) {
	case Slot::Ring:
		return "finger";
	case Slot::Cloak:
		return "back";
	case Slot::Belt:
		return "waist";
	default:
		return slotText(slot);
	}
}

} // namespace

ItemInfoBox itemInfoBox(
	const Tables& tables,
	const PartyTables& partyTables,
	const Item& held,
	const Character* reader,
	double now
) {
	ItemInfoBox box{.name = itemName(tables, held)};
	const ItemRow* row = tables.item(held.id);
	if (row == nullptr)
		return box;
	const ItemRow& item = *row;
	box.type = itemType(item);
	if (item.damage.count > 0) {
		// The attack bonus counts on the damage too (plan sword-types).
		box.lines.push_back(
			"Damage: " + diceText(item.damage) + (item.attack != 0 ? std::format(" {:+}", item.attack) : "")
		);
		if (item.attack != 0)
			box.lines.push_back(std::format("Attack: {:+}", item.attack));
	}
	if (item.armour > 0)
		box.lines.push_back(std::format("Armour: {:+}", item.armour));
	if (item.kind == ItemKind::Potion && held.identified) { // plan alchemy-base
		box.lines.push_back(std::format("Power: {}", held.power));
		if (const std::string timed = potionText(item, held.power); !timed.empty())
			box.lines.push_back(timed);
	}
	if (item.kind == ItemKind::Reagent) // its row's, added to the brewer's (plan alchemy-elements)
		box.lines.push_back(std::format("Power: {}", item.power));
	if (const EnchantmentRow* e = activeEnchantment(tables, held))
		box.lines.push_back("Special: " + enchantmentText(*e, held.amount));
	if (item.coatDamage > 0 && held.identified) // plan weapon-oils
		box.lines.push_back(oilText(item, held.power));
	if (held.coat.on())
		box.lines.push_back(coatText(held.coat, now));
	if (held.hardened)
		box.lines.emplace_back("Hardened");
	if (item.potion == PotionEffect::Harden && held.identified) // plan alchemy-master
		box.lines.push_back(std::format("Hardens an item for good: {} % of the breaks spared", HARDENED_SAVES));
	if (item.slot)
		box.lines.push_back(std::format("Worn on: {}{}", wornText(*item.slot), item.twoHanded ? ", two-handed" : ""));
	if (item.skill != Skill::None) {
		std::string needs = "Needs: " + partyTables.skill(item.skill).name;
		if (item.rank != Rank::Normal)
			needs += " at " + partyTables.rankName[static_cast<size_t>(item.rank)];
		box.lines.push_back(std::move(needs));
	}
	if (held.broken) { // plan repair-skill
		box.state = "Broken";
		box.hints.push_back(
			std::format(
				"It does nothing until mended. Right-click to repair ({} {})",
				partyTables.skill(Skill::Repair).name,
				repairDifficulty(tables, held)
			)
		);
	}
	if (!held.identified) {
		box.state = held.broken ? "Broken, not identified" : "Not identified";
		// Not the power it takes (plan identify-no-hint).
		box.hints.emplace_back("Its magic does not work until identified. Right-click to identify");
		box.value = "?";
	} else {
		box.value = std::to_string(itemValue(tables, held));
		box.description = item.description;
	}
	// Plan letters-runes: only a reader who knows its script and tongue reads it.
	if (reader != nullptr)
		if (const ReadCheck check = canRead(*reader, item); check != ReadCheck::Ok) {
			box.reading.push_back(readRefusal(partyTables, *reader, item, check));
			return box;
		}
	if (const SpellRow* spell = tables.spell(item.teaches))
		box.lines.push_back("Teaches: " + spell->name);
	if (const SpellRow* spell = tables.spell(item.casts)) // plan spell-scrolls
		box.lines.push_back(
			std::format(
				"Casts once: {} at level {}, {}",
				spell->name,
				item.castLevel,
				partyTables.rankName[static_cast<size_t>(item.castRank)]
			)
		);
	for (const auto paragraph : std::views::split(tables.textOf(item.text), '\n')) // plan invitation-letter
		box.reading.emplace_back(std::string_view(paragraph));
	std::erase(box.reading, std::string{}); // an item without a text
	return box;
}

// --- Identifying ---

Item* itemAt(
	Party& party,
	int member,
	const Tables& tables,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
) {
	Character& c = party.members[static_cast<size_t>(member)];
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, x, y)) {
		PlacedItem* placed = c.inventory.at(cell->first, cell->second);
		return placed != nullptr ? &placed->item : nullptr;
	}
	const int position = dollItemAt(layout, tables, c, pictures, x, y);
	return position >= 0 ? &c.doll[static_cast<size_t>(position)] : nullptr;
}

std::string repairAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
) {
	Item* item = itemAt(party, member, tables, layout, pictures, x, y);
	return item != nullptr ? repairByParty(tables, partyTables, party, *item) : std::string{};
}

std::string identifyAt(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int member,
	const CharacterScreenLayout& layout,
	ItemPictures& pictures,
	float x,
	float y
) {
	Item* item = itemAt(party, member, tables, layout, pictures, x, y);
	if (item == nullptr)
		return {};
	Character& c = party.members[static_cast<size_t>(member)];
	const IdentifyCheck check = identify(tables, c, *item);
	return identifyText(tables, partyTables, c, *item, check);
}
