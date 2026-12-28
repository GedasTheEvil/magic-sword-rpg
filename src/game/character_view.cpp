#include "character_view.h"
#include "item_info_view.h"
#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../rules/awards.h"
#include "../rules/bounties.h"
#include "../rules/hirelings.h"
#include "../rules/quests.h"
#include "../world/item_row.h"
#include "../world/rule_names.h"
#include "../rules/class_row.h"
#include "../rules/party_path.h"
#include "../rules/party_tables.h"
#include "../rules/quest_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>
#include <optional>
#include <string>
#include <utility>

namespace {

using ui::Rect;

const ui::Color WHITE = {1.f, 1.f, 1.f};

} // namespace

int CharacterView::dollTexture(int portrait, DollPart part) {
	if (part == DollPart::Item) { // the room
		if (!roomLoaded_) {
			roomLoaded_ = true;
			if (room_.LoadPNG(MEDIA_DIR "textures/doll/room.png", TexFilter::Flat) != 0)
				room_.ClampToEdge();
		}
		return static_cast<int>(room_.ID());
	}
	auto [it, added] = figures_.try_emplace(std::pair{portrait, part});
	if (added) {
		const std::string path =
			std::format("{}textures/doll/{}/{}.png", MEDIA_DIR, portrait, part == DollPart::Figure ? "figure" : "hand");
		if (it->second.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}

int CharacterView::glovedFist(const Tables& tables, const Character& c) {
	const Item& on = c.doll[static_cast<size_t>(Slot::Hands)];
	const ItemRow* row = on.empty() ? nullptr : tables.item(on.id);
	if (row == nullptr)
		return 0;
	auto [it, added] = gloves_.try_emplace(row->picture);
	if (added) {
		const std::string path = std::format("{}textures/doll/{}/hand.png", MEDIA_DIR, row->picture);
		if (it->second.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}

void CharacterView::draw(const CharacterViewFrame& frame, int resX, int resY) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY));
	ui::beginShapes();
	// On the full screen's ground (ui::screenGround, drawn before the party bar; plan full-screen-screens).
	const CharacterScreenLayout layout = characterScreen(frame.page);

	if (frame.page == CharacterPage::Stats)
		stats(frame, layout);
	else if (frame.page == CharacterPage::Skills)
		skills(frame, layout);
	else if (frame.page == CharacterPage::Awards)
		awards(frame, layout);
	else
		grid(frame, layout);
	buttons(frame, layout);
	doll(frame, layout);
	if (frame.held == nullptr && frame.pointer)
		pointedInfo(frame, layout);
	ui::drawInfo(small_);

	// The dragged item last, over everything: the cell it was taken by under the pointer.
	if (frame.held != nullptr && frame.pointer)
		if (const ItemRow* item = frame.tables->item(frame.held->item.id)) {
			const float cell = layout.cell;
			const ItemCells cells = frame.held->cells;
			const float w = static_cast<float>(cells.w) * cell, h = static_cast<float>(cells.h) * cell;
			const float left = frame.x - (static_cast<float>(frame.held->grabX) + 0.5f) * cell;
			const float top = frame.y + (static_cast<float>(frame.held->grabY) + 0.5f) * cell;
			ui::beginShapes();
			icons_.draw(*item, {left, top - h, w, h});
		}
	ui::endScreen();
}

void CharacterView::doll(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const Rect& d = layout.doll;
	if (const int room = dollTexture(c.portrait, DollPart::Item); room != 0)
		ui::texturedRect(d, room, WHITE);
	else
		ui::field(d, 1.f, ui::LINEN_SHADE);
	// The layers back to front; the item under the pointer brightens a little.
	const int hovered = frame.pointer && frame.held == nullptr
							? dollItemAt(layout, tables, c, *frame.pictures, frame.x, frame.y)
							: -1;
	for (const DollLayer& l : dollLayers(layout, tables, c, *frame.pictures)) {
		if (l.part != DollPart::Item) {
			if (const int id = dollTexture(c.portrait, l.part); id != 0)
				ui::texturedRect(l.rect, id, WHITE);
			if (const int glove = l.part == DollPart::Fist ? glovedFist(tables, c) : 0; glove != 0)
				ui::texturedRect(l.rect, glove, WHITE);
			continue;
		}
		const Item& on = c.doll[static_cast<size_t>(l.position)];
		const ItemRow* item = tables.item(on.id);
		if (item == nullptr)
			continue;
		const int id = icons_.texture(*item);
		if (id == 0) {
			ui::field(l.rect, 1.f);
			continue;
		}
		const ui::Color look = on.broken			   ? ItemIcons::BROKEN_TINT // plan repair-skill
							   : l.position == hovered ? ui::Color{1.25f, 1.2f, 1.05f}
													   : WHITE;
		ui::texturedRect(l.rect, id, look);
		if (!on.identified)
			ItemIcons::unknownMark(l.rect, small_);
		if (on.coat.on())
			ItemIcons::coatMark(l.rect, on.coat);
	}
	// While an item is dragged over the doll, its frame says whether it would be put on (or swapped in for what is in
	// the way, or a potion drunk; plan inventory-ux): green, else red.
	const ItemRow* held = frame.held != nullptr ? tables.item(frame.held->item.id) : nullptr;
	if (held != nullptr && frame.pointer && d.contains(frame.x, frame.y)) {
		const int target = dollPositionFor(tables, c, *held);
		const EquipCheck check = target >= 0 ? canEquip(tables, c, *held, target) : EquipCheck::NotWorn;
		const bool fits = held->kind == ItemKind::Potion || !held->teaches.empty() || !held->casts.empty() ||
						  check == EquipCheck::Ok || check == EquipCheck::SlotTaken;
		ui::strokeRect(d, fits ? ui::HEALTH_FULL : ui::ORNAMENT_RED, 1.f, 2.5f);
	} else
		ui::strokeRect(d, ui::WOOD, 1.f, 1.5f);

	// The name on a field label at the panel's top: dark text reads on any skin.
	const ClassRow* row = frame.partyTables->classRow(c.classId);
	const std::string title =
		std::format("{}, {} level {}", c.name, row != nullptr ? className(*row, c.sex) : c.classId, c.level);
	const float titleW = std::min(body_.TextWidth(title.c_str()) + 5.f, layout.title.w);
	const Rect label = {layout.title.cx() - titleW / 2, layout.title.y, titleW, layout.title.h};
	ui::field(label, 0.92f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.f);
	ui::beginText();
	ui::textCenteredIn(body_, label, title.c_str(), ui::palette().ink);
	ui::beginShapes();
}

void CharacterView::buttons(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	for (size_t b = 0; b < layout.buttons.size(); b++) {
		const Rect& r = layout.buttons[b];
		const auto button = static_cast<ScreenButton>(b);
		const bool on = button == pageButton(frame.page); // this page
		const bool hovered = frame.pointer && frame.held == nullptr && r.contains(frame.x, frame.y);
		const Rect t = ui::tile(r, on ? ui::TileStyle::Red : ui::TileStyle::Linen, hovered, false);
		ui::beginText();
		ui::textCenteredIn(heading_, t, SCREEN_BUTTON_NAMES[b], on ? ui::LINEN : ui::palette().ink);
		ui::beginShapes();
	}
}

void CharacterView::grid(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const Rect& g = layout.grid;
	// The skin's grid picture (wood-iron's granite setts, plan dark-character-screen), else its field with lines.
	const bool setts = ui::gridPicture(g);
	if (!setts) {
		ui::field(g, 1.f);
		for (int x = 1; x < GRID_WIDTH; x++) {
			const float lx = g.x + static_cast<float>(x) * layout.cell;
			ui::line(lx, g.y, lx, g.y + g.h, ui::palette().rule, 1.f, 1.f);
		}
		for (int y = 1; y < GRID_HEIGHT; y++) {
			const float ly = g.y + static_cast<float>(y) * layout.cell;
			ui::line(g.x, ly, g.x + g.w, ly, ui::palette().rule, 1.f, 1.f);
		}
	}
	// While an item is dragged over the grid, the cells it would take show: green where it fits, red where not.
	if (frame.held != nullptr && frame.pointer) {
		const DropTarget t = dropTarget(layout, tables, c, *frame.held, frame.x, frame.y, -1);
		// A brew: the item brewed into (plan alchemy-base); an oil: its weapon (plan weapon-oils).
		const bool onItem = t.on == DropOn::Mix || (t.on == DropOn::Oil && t.position < 0);
		if (t.on == DropOn::Grid || onItem) {
			const PlacedItem* under = onItem ? c.inventory.at(t.x, t.y) : nullptr;
			// Red on the same potion: nothing to brew.
			const bool fits = under != nullptr ? under->item.id != frame.held->item.id
											   : c.inventory.fits(t.x, t.y, frame.held->cells);
			const Rect r = under != nullptr ? gridRect(layout, under->x, under->y, under->cells)
											: gridRect(layout, t.x, t.y, frame.held->cells);
			const ui::Color colour = fits ? ui::HEALTH_FULL : ui::ORNAMENT_RED;
			ui::fillRect(r, colour, colour, 0.25f);
			ui::strokeRect(r, colour, 0.8f, 1.5f);
		}
	}
	for (const PlacedItem& p : c.inventory.items()) {
		const Rect r = gridRect(layout, p.x, p.y, p.cells);
		const bool hovered = frame.pointer && frame.held == nullptr && r.contains(frame.x, frame.y);
		if (hovered)
			ui::hoverFill(r);
		if (const ItemRow* item = tables.item(p.item.id))
			icons_.draw(*item, r, 1.f, p.item.broken ? ItemIcons::BROKEN_TINT : ItemIcons::WHOLE);
		if (hovered && setts) // a light rim on the stones
			ui::strokeRect(r, ui::palette().ink, 0.6f, 1.5f);
		if (!p.item.identified)
			ItemIcons::unknownMark(r, small_);
		if (p.item.coat.on())
			ItemIcons::coatMark(r, p.item.coat);
	}
	ui::strokeRect(g, ui::WOOD, 1.f, 1.5f);
}

void CharacterView::stats(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const ui::Palette& ink = ui::palette();
	const Tables& tables = *frame.tables;
	const PartyTables& partyTables = *frame.partyTables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const StatsPageLayout page = statsPage(layout, hasFlatResistance(c));
	// The header: the name and the class left, the skill points right (green above 0).
	ui::field(page.header, 1.f);
	ui::strokeRect(page.header, ui::WOOD, 1.f, 1.5f);
	for (const Rect& p : page.panels) {
		ui::field(p, 1.f);
		ui::strokeRect(p, ui::WOOD, 1.f, 1.5f);
	}
	const auto& rows = page.rows;
	const std::optional<StatRow> pointed = frame.pointer && frame.held == nullptr ? statRowAt(page, frame.x, frame.y)
																				  : std::nullopt;
	if (pointed)
		ui::hoverFill(rows[static_cast<size_t>(*pointed)]);
	ui::beginText();
	const ClassRow* row = partyTables.classRow(c.classId);
	pageHeader(
		page.header,
		std::format("{} the {}", c.name, row != nullptr ? className(*row, c.sex) : c.classId),
		c.skillPoints
	);
	// The rows: the label left; the current number right-aligned at a column, its base after a "/".
	for (int r = 0; r < STAT_ROWS; r++) {
		const Rect& at = rows[static_cast<size_t>(r)];
		if (at.w <= 0.f)
			continue; // a flat resistance the character has not
		const StatLine line = statLine(tables, partyTables, c, static_cast<StatRow>(r), frame.reputation);
		const ui::Color colour = line.colour ? ui::mix({line.colour->r, line.colour->g, line.colour->b}, ink.ink, 0.35f)
								 : line.tone == StatTone::Up   ? ink.inkGreen
								 : line.tone == StatTone::Down ? ink.inkRed
															   : ink.ink;
		ui::textMiddle(body_, at.x, at.cy(), line.label.c_str(), ink.ink);
		if (const auto row = static_cast<StatRow>(r); row == StatRow::Condition || row == StatRow::QuickSpell ||
													  row == StatRow::Homeland || row == StatRow::Reputation ||
													  row >= FIRST_FLAT) {
			// right after its label, MM's
			ui::textMiddle(
				body_,
				at.x + body_.TextWidth(line.label.c_str()) + (row >= FIRST_FLAT ? 0.7f : 1.5f),
				at.cy(),
				line.value.c_str(),
				colour
			);
			continue;
		}
		const float slash = at.x + at.w * 0.72f; // the "/" column
		const float valueW = body_.TextWidth(line.value.c_str());
		if (line.base.empty()) {
			ui::textMiddle(body_, at.x + at.w - valueW, at.cy(), line.value.c_str(), colour);
			continue;
		}
		ui::textMiddle(body_, slash - 1.f - valueW, at.cy(), line.value.c_str(), colour);
		const std::string base = "/ " + line.base;
		ui::textMiddle(body_, slash, at.cy(), base.c_str(), ink.ink);
	}
	ui::beginShapes();
}

void CharacterView::pageHeader(const Rect& h, const std::string& title, int skillPoints) {
	const ui::Palette& ink = ui::palette();
	ui::textMiddle(heading_, h.x + 2.f, h.cy(), title.c_str(), ink.ink);
	if (skillPoints < 0)
		return;
	const std::string points = std::to_string(skillPoints);
	const float pointsW = heading_.TextWidth(points.c_str());
	ui::textMiddle(
		heading_,
		h.x + h.w - 2.f - pointsW,
		h.cy(),
		points.c_str(),
		skillPoints > 0 ? ink.inkGreen : ink.ink
	);
	const char* label = "Skill points: ";
	ui::textMiddle(heading_, h.x + h.w - 2.f - pointsW - heading_.TextWidth(label), h.cy(), label, ink.ink);
}

void CharacterView::skills(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const ui::Palette& ink = ui::palette();
	const PartyTables& partyTables = *frame.partyTables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const SkillsPageLayout page = skillsPage(layout, partyTables, c);
	ui::field(page.header, 1.f);
	ui::strokeRect(page.header, ui::WOOD, 1.f, 1.5f);
	for (const Rect& p : page.panels) {
		ui::field(p, 1.f);
		ui::strokeRect(p, ui::WOOD, 1.f, 1.5f);
	}
	const std::optional<Skill> pointed = frame.pointer && frame.held == nullptr ? skillRowAt(page, frame.x, frame.y)
																				: std::nullopt;
	for (const SkillPageRow& row : page.rows)
		if (pointed == row.skill)
			ui::hoverFill(row.rect);
	// A rule under each heading.
	for (const SkillHeading& h : page.headings)
		ui::line(h.rect.x, h.rect.y, h.rect.x + h.rect.w, h.rect.y, ink.rule, 1.f, 1.f);
	ui::beginText();
	pageHeader(page.header, "Skills for " + c.name, c.skillPoints);
	// The headings: the group left, "Level" right; the rows: the name and its rank (none for normal) left, the level
	// right, green when the points can raise it now.
	const float headingH = page.headings[0].rect.h;
	Font& rowFont = headingH < 2.8f ? small_ : body_;
	for (const SkillHeading& h : page.headings) {
		const Rect& r = h.rect;
		ui::textMiddle(rowFont, r.x, r.cy(), SKILL_GROUP_TITLES[std::to_underlying(h.group)], ink.inkDim);
		ui::textMiddle(rowFont, r.x + r.w - rowFont.TextWidth("Level"), r.cy(), "Level", ink.inkDim);
	}
	for (const SkillPageRow& row : page.rows) {
		const Rect& r = row.rect;
		const SkillLevel& known = c.baseSkill(row.skill);
		const ui::Color colour = canRaiseSkill(c, row.skill) == RaiseCheck::Ok ? ink.inkGreen : ink.ink;
		const std::string& name = partyTables.skill(row.skill).name;
		ui::textMiddle(rowFont, r.x, r.cy(), name.c_str(), colour);
		if (known.rank != Rank::Normal) {
			const std::string rank = partyTables.rankName[std::to_underlying(known.rank)];
			ui::textMiddle(rowFont, r.x + rowFont.TextWidth(name.c_str()) + 1.2f, r.cy(), rank.c_str(), ink.inkDim);
		}
		const std::string level = skillLevelText(c, row.skill);
		ui::textMiddle(rowFont, r.x + r.w - rowFont.TextWidth(level.c_str()), r.cy(), level.c_str(), colour);
	}
	ui::beginShapes();
}

AwardSplit CharacterView::awardSplit() const {
	return [this](const std::string& text, float width) { return ui::wrap(body_, text, width); };
}

void CharacterView::awards(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const ui::Palette& ink = ui::palette();
	const PartyTables& partyTables = *frame.partyTables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const AwardsPageLayout page = awardsPage(
		layout,
		partyTables,
		*frame.party,
		frame.shown,
		frame.awardsScroll,
		awardSplit(),
		bountyLog(*frame.tables, *frame.party)
	);
	ui::field(page.header, 1.f);
	ui::strokeRect(page.header, ui::WOOD, 1.f, 1.5f);
	ui::field(page.panel, 1.f);
	ui::strokeRect(page.panel, ui::WOOD, 1.f, 1.5f);
	const AwardLine* pointed = frame.pointer && frame.held == nullptr ? awardLineAt(page, frame.x, frame.y) : nullptr;
	for (const AwardLine& line : page.lines) {
		if (!line.isRow() && !line.following && !line.bounty) // a rule under each heading
			ui::line(line.rect.x, line.rect.y, line.rect.x + line.rect.w, line.rect.y, ink.rule, 1.f, 1.f);
		else if (pointed != nullptr && line.award == pointed->award && line.quest == pointed->quest &&
				 line.path == pointed->path)
			ui::hoverFill(line.rect); // every line of the text
	}
	ui::beginText();
	const ClassRow* row = partyTables.classRow(c.classId);
	pageHeader(
		page.header,
		std::format("Awards for {} the {}", c.name, row != nullptr ? className(*row, c.sex) : c.classId),
		-1
	);
	if (page.empty)
		ui::textCenteredIn(heading_, page.panel, "No awards yet", ink.inkDim);
	for (const AwardLine& line : page.lines) {
		const Rect& r = line.rect;
		if (line.isRow() || line.bounty)
			ui::textMiddle(
				body_,
				r.x + AWARD_INDENT + (line.more ? AWARD_MORE_INDENT : 0.f),
				r.cy(),
				line.text.c_str(),
				ink.ink
			);
		else if (line.following) // plan hirelings
			ui::textMiddle(body_, r.x + 2.f, r.cy(), followersText(*frame.tables, *frame.party).c_str(), ink.ink);
		else
			ui::textMiddle(
				body_,
				r.x,
				r.cy(),
				line.current ? CURRENT_QUESTS_TITLE : AWARD_KIND_TITLES[std::to_underlying(line.kind)],
				ink.inkDim
			);
	}
	// More lines above or below: a mark at the panel's right edge (the wheel scrolls).
	if (page.scroll > 0)
		ui::textMiddle(body_, page.panel.x + page.panel.w - 4.f, page.lines.front().rect.cy(), "^", ink.inkDim);
	if (page.scroll < page.maxScroll)
		ui::textMiddle(body_, page.panel.x + page.panel.w - 4.f, page.lines.back().rect.cy(), "v", ink.inkDim);
	ui::beginShapes();
}

void CharacterView::itemInfo(const CharacterViewFrame& frame, const Character& c, const Item& item) {
	drawItemInfo(
		infoFonts_,
		icons_,
		*frame.pictures,
		*frame.tables,
		item,
		itemInfoBox(*frame.tables, *frame.partyTables, item, &c, frame.now)
	);
}

void CharacterView::pointedInfo(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	if (frame.page == CharacterPage::Awards) {
		const AwardsPageLayout page = awardsPage(
			layout,
			*frame.partyTables,
			*frame.party,
			frame.shown,
			frame.awardsScroll,
			awardSplit(),
			bountyLog(*frame.tables, *frame.party)
		);
		if (const AwardLine* line = awardLineAt(page, frame.x, frame.y)) {
			// Its row, then the longer text (a current quest: what its giver asked) wrapped to a readable width.
			const bool quest = line->quest != nullptr;
			if (line->path != Path::None) { // plan path-choice
				std::string text = pathTitle(line->path);
				for (const std::string& part : ui::wrap(small_, pathInfo(line->path), 60.f))
					text += "\n" + part;
				ui::info(line->rect, text);
				return;
			}
			std::string text = quest ? questLogLine(*frame.party, *line->quest)
									 : awardText(*frame.partyTables, c, *line->award);
			for (const std::string& part : ui::wrap(
					 small_,
					 quest ? line->quest->offer : awardText(*frame.partyTables, c, *line->award, true),
					 60.f
				 ))
				text += "\n" + part;
			if (quest) // plan promotion-quests: a quest in pieces, what is brought and missing
				for (const std::string& part : ui::wrap(small_, piecesText(*frame.party, *line->quest), 60.f))
					text += "\n" + part;
			ui::info(line->rect, text);
			return;
		}
	}
	if (frame.page == CharacterPage::Skills) {
		const SkillsPageLayout page = skillsPage(layout, *frame.partyTables, c);
		for (const SkillPageRow& row : page.rows)
			if (row.rect.contains(frame.x, frame.y)) {
				ui::info(row.rect, skillInfo(*frame.partyTables, c, row.skill));
				return;
			}
	}
	if (frame.page == CharacterPage::Stats) {
		const StatsPageLayout page = statsPage(layout, hasFlatResistance(c));
		if (const std::optional<StatRow> row = statRowAt(page, frame.x, frame.y)) {
			ui::info(
				page.rows[static_cast<size_t>(*row)],
				statInfo(tables, *frame.partyTables, c, *row, frame.reputation)
			);
			return;
		}
	}
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, frame.x, frame.y)) {
		if (const PlacedItem* p = c.inventory.at(cell->first, cell->second))
			itemInfo(frame, c, p->item);
		return;
	}
	const int position = dollItemAt(layout, tables, c, *frame.pictures, frame.x, frame.y);
	if (position >= 0)
		itemInfo(frame, c, c.doll[static_cast<size_t>(position)]);
}
