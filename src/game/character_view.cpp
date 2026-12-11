#include "character_view.h"
#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include <format>
#include <string>

namespace {

using ui::Rect;

// The empty wells' labels; the rings have none (too small).
constexpr std::array<const char*, static_cast<size_t>(Slot::Ring)> WELL_LABELS =
	{"Main", "Off", "Ranged", "Head", "Body", "Cloak", "Belt", "Hands", "Feet", "Neck"};

} // namespace

const CharacterView::Picture& CharacterView::picture(const ItemRow& item) {
	auto [it, added] = pictures_.try_emplace(item.id);
	if (added) {
		const std::string path = MEDIA_DIR "textures/inventory/" + item.picture + ".png";
		if (it->second.texture.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			it->second.texture.ClampToEdge();
		it->second.cells = itemCellsOf(item, MEDIA_DIR);
	}
	return it->second;
}

void CharacterView::itemPicture(const ItemRow& item, const Rect& r, float alpha) {
	const Picture& p = picture(item);
	if (p.texture.ID() != 0)
		ui::texturedRect(r, p.texture.ID(), {1.f, 1.f, 1.f}, 0, 0, 1, 1, alpha);
	else
		ui::field(r, alpha);
}

void CharacterView::unknownMark(const Rect& r) {
	const float side = 2.2f;
	const Rect mark = {r.x + r.w - side - 0.2f, r.y + r.h - side - 0.2f, side, side};
	ui::field(mark, 1.f);
	ui::strokeRect(mark, ui::WOOD_LIGHT, 1.f, 1.f);
	ui::beginText();
	ui::textCenteredIn(small_, mark, "?", ui::ORNAMENT_RED, 1.f);
	ui::beginShapes();
}

void CharacterView::draw(const CharacterViewFrame& frame, int resX, int resY, int now) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	ui::beginCanvas(area);
	ui::beginShapes();
	// The 3D view dims; the party bar and its message line below dimTop stay as they are.
	const float dimY = area.y + area.h * frame.dimTop;
	ui::fillRect({area.x, dimY, area.w, area.y + area.h - dimY}, ui::BLACK, ui::BLACK, 0.45f);
	const CharacterScreenLayout layout = characterScreen();
	const Rect& page = layout.page;
	ui::fillRect({page.x + 1.f, page.y - 1.2f, page.w, page.h}, ui::BLACK, ui::BLACK, 0.4f);
	ui::panel(page, 1.f);

	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const ClassRow* row = frame.partyTables->classRow(c.classId);
	const std::string title =
		std::format("{}, {} level {}", c.name, row != nullptr ? className(*row, c.sex) : c.classId, c.level);
	// The title on a field label of its own, the ornament band either side: dark text reads on any skin's panel.
	const float titleW = title_.TextWidth(title.c_str()) + 8.f;
	const Rect label = {layout.title.cx() - titleW / 2, layout.title.y, titleW, layout.title.h};
	const float bandH = 2.4f, bandY = layout.title.cy() - bandH / 2;
	ui::ornamentBand({layout.title.x, bandY, label.x - 1.f - layout.title.x, bandH});
	ui::ornamentBand(
		{label.x + label.w + 1.f, bandY, layout.title.x + layout.title.w - label.x - label.w - 1.f, bandH}
	);
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	// Its portrait left of the name, the face the bar shows (plan portraits).
	const Rect face = {label.x - label.h - 1.f, label.y, label.h, label.h};
	const int hurtAt = frame.faces != nullptr ? frame.faces->hurtAt(frame.shown) : -1;
	const Expression look = expressionOf(worstCondition(*frame.partyTables, c.conditions), hurtAt, now);
	if (const int id = portraits_.texture(c.portrait, look); id != 0) {
		ui::texturedRect(face, id, {1.f, 1.f, 1.f});
		ui::strokeRect(face, ui::WOOD, 1.f, 1.5f);
	}
	ui::beginText();
	ui::textCenteredIn(title_, label, title.c_str(), ui::INK);
	ui::beginShapes();

	doll(frame, layout);
	grid(frame, layout);
	if (frame.held == nullptr && frame.pointer)
		hoverTooltip(frame, layout);
	ui::drawTooltip(small_, now);

	// The dragged item last, over everything: the cell it was taken by under the pointer.
	if (frame.held != nullptr && frame.pointer)
		if (const ItemRow* item = frame.tables->item(frame.held->item.id)) {
			const float cell = layout.cell;
			const ItemCells cells = frame.held->cells;
			const float w = static_cast<float>(cells.w) * cell, h = static_cast<float>(cells.h) * cell;
			const float left = frame.x - (static_cast<float>(frame.held->grabX) + 0.5f) * cell;
			const float top = frame.y + (static_cast<float>(frame.held->grabY) + 0.5f) * cell;
			ui::beginShapes();
			ui::fillRect({left + 0.8f, top - h - 1.f, w, h}, ui::BLACK, ui::BLACK, 0.3f);
			itemPicture(*item, {left, top - h, w, h});
		}
	ui::endScreen();
}

void CharacterView::doll(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	ui::field(layout.doll, 1.f, ui::LINEN_SHADE);
	ui::strokeRect(layout.doll, ui::WOOD, 1.f, 1.5f);
	const ItemRow* held = frame.held != nullptr ? tables.item(frame.held->item.id) : nullptr;
	// While an item is dragged over the doll, the well it would go to shows; red when it would be refused.
	int target = -1;
	bool fits = false;
	if (held != nullptr && frame.pointer && layout.doll.contains(frame.x, frame.y)) {
		target = dollPositionFor(tables, c, *held, wellAt(layout, frame.x, frame.y));
		fits = target >= 0 && canEquip(tables, c, *held, target) == EquipCheck::Ok;
	}
	for (int p = 0; p < DOLL_POSITIONS; p++) {
		const Rect& well = layout.wells[static_cast<size_t>(p)];
		const int by = coveredBy(tables, c, p);
		const bool hovered = frame.pointer && frame.held == nullptr && by >= 0 && well.contains(frame.x, frame.y);
		ui::field(well, 1.f, hovered ? ui::LINEN_HOVER : by >= 0 && by != p ? ui::LINEN_SHADE : ui::LINEN);
		ui::strokeRect(well, ui::WOOD_LIGHT, 1.f, 1.f);
		if (by < 0 && slotOf(p) != Slot::Ring) {
			ui::beginText();
			ui::textCenteredIn(small_, well, WELL_LABELS[static_cast<size_t>(p)], ui::INK_DIM, 0.8f);
			ui::beginShapes();
		}
	}
	for (int p = 0; p < DOLL_POSITIONS; p++) {
		const Item& on = c.doll[static_cast<size_t>(p)];
		const ItemRow* item = on.empty() ? nullptr : tables.item(on.id);
		if (item == nullptr)
			continue;
		const Rect r = dollRect(layout, p, picture(*item).cells, item->dollX, item->dollY);
		itemPicture(*item, r);
		if (!on.identified)
			unknownMark(r);
	}
	if (target >= 0) {
		const Rect& well = layout.wells[static_cast<size_t>(target)];
		ui::strokeRect(well, fits ? ui::HEALTH_FULL : ui::ORNAMENT_RED, 1.f, 2.f);
	}
}

void CharacterView::grid(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	const Rect& g = layout.grid;
	ui::field(g, 1.f);
	for (int x = 1; x < GRID_WIDTH; x++) {
		const float lx = g.x + static_cast<float>(x) * layout.cell;
		ui::line(lx, g.y, lx, g.y + g.h, ui::LINEN_SHADE, 1.f, 1.f);
	}
	for (int y = 1; y < GRID_HEIGHT; y++) {
		const float ly = g.y + static_cast<float>(y) * layout.cell;
		ui::line(g.x, ly, g.x + g.w, ly, ui::LINEN_SHADE, 1.f, 1.f);
	}
	// While an item is dragged over the grid, the cells it would take show: green where it fits, red where not.
	if (frame.held != nullptr && frame.pointer) {
		const DropTarget t = dropTarget(layout, tables, c, *frame.held, frame.x, frame.y, -1);
		if (t.on == DropOn::Grid) {
			const bool fits = c.inventory.fits(t.x, t.y, frame.held->cells);
			const Rect r = gridRect(layout, t.x, t.y, frame.held->cells);
			const ui::Color colour = fits ? ui::HEALTH_FULL : ui::ORNAMENT_RED;
			ui::fillRect(r, colour, colour, 0.25f);
		}
	}
	for (const PlacedItem& p : c.inventory.items()) {
		const Rect r = gridRect(layout, p.x, p.y, p.cells);
		const bool hovered = frame.pointer && frame.held == nullptr && r.contains(frame.x, frame.y);
		if (hovered)
			ui::fillRect(r, ui::LINEN_HOVER, ui::LINEN_HOVER, 1.f);
		if (const ItemRow* item = tables.item(p.item.id))
			itemPicture(*item, r);
		if (!p.item.identified)
			unknownMark(r);
	}
	ui::strokeRect(g, ui::WOOD, 1.f, 1.5f);
}

void CharacterView::hoverTooltip(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	const Tables& tables = *frame.tables;
	const Character& c = frame.party->members[static_cast<size_t>(frame.shown)];
	if (const std::optional<std::pair<int, int>> cell = gridCellAt(layout, frame.x, frame.y)) {
		if (const PlacedItem* p = c.inventory.at(cell->first, cell->second))
			ui::tooltip(gridRect(layout, p->x, p->y, p->cells), itemText(tables, *frame.partyTables, p->item));
		return;
	}
	const int well = wellAt(layout, frame.x, frame.y);
	const int by = coveredBy(tables, c, well);
	if (by < 0)
		return;
	ui::tooltip(
		layout.wells[static_cast<size_t>(well)],
		itemText(tables, *frame.partyTables, c.doll[static_cast<size_t>(by)])
	);
}
