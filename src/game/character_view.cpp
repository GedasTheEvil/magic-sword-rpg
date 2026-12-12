#include "character_view.h"
#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include <format>
#include <string>

namespace {

using ui::Rect;

const ui::Color WHITE = {1.f, 1.f, 1.f};

} // namespace

int CharacterView::picture(const ItemRow& item) {
	auto [it, added] = pictures_.try_emplace(item.id);
	if (added) {
		const std::string path = MEDIA_DIR "textures/inventory/" + item.picture + ".png";
		if (it->second.LoadPNG(path.c_str(), TexFilter::Flat) != 0)
			it->second.ClampToEdge();
	}
	return static_cast<int>(it->second.ID());
}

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

void CharacterView::itemPicture(const ItemRow& item, const Rect& r, float alpha) {
	if (const int id = picture(item); id != 0)
		ui::texturedRect(r, id, WHITE, 0, 0, 1, 1, alpha);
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

	grid(frame, layout);
	buttons(frame, layout);
	doll(frame, layout);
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
			itemPicture(*item, {left, top - h, w, h});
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
			continue;
		}
		const Item& on = c.doll[static_cast<size_t>(l.position)];
		const ItemRow* item = tables.item(on.id);
		if (item == nullptr)
			continue;
		const int id = picture(*item);
		if (id == 0) {
			ui::field(l.rect, 1.f);
			continue;
		}
		ui::texturedRect(l.rect, id, l.position == hovered ? ui::Color{1.25f, 1.2f, 1.05f} : WHITE);
		if (!on.identified)
			unknownMark(l.rect);
	}
	// While an item is dragged over the doll, its frame says whether it would be put on: green, else red.
	const ItemRow* held = frame.held != nullptr ? tables.item(frame.held->item.id) : nullptr;
	if (held != nullptr && frame.pointer && d.contains(frame.x, frame.y)) {
		const int target = dollPositionFor(tables, c, *held);
		const bool fits = target >= 0 && canEquip(tables, c, *held, target) == EquipCheck::Ok;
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
	ui::textCenteredIn(body_, label, title.c_str(), ui::INK);
	ui::beginShapes();
}

void CharacterView::buttons(const CharacterViewFrame& frame, const CharacterScreenLayout& layout) {
	for (size_t b = 0; b < layout.buttons.size(); b++) {
		const Rect& r = layout.buttons[b];
		const bool on = static_cast<ScreenButton>(b) == ScreenButton::Inventory; // this page
		const bool hovered = frame.pointer && frame.held == nullptr && r.contains(frame.x, frame.y);
		const Rect t = ui::tile(r, on ? ui::TileStyle::Red : ui::TileStyle::Linen, hovered, false);
		ui::beginText();
		ui::textCenteredIn(heading_, t, SCREEN_BUTTON_NAMES[b], on ? ui::LINEN : ui::INK);
		ui::beginShapes();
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
	const int position = dollItemAt(layout, tables, c, *frame.pictures, frame.x, frame.y);
	if (position < 0)
		return;
	for (const DollLayer& l : dollLayers(layout, tables, c, *frame.pictures))
		if (l.part == DollPart::Item && l.position == position)
			ui::tooltip(l.rect, itemText(tables, *frame.partyTables, c.doll[static_cast<size_t>(position)]));
}
