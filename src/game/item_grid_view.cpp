#include "item_grid_view.h"
#include "../render/ui_draw.h"

using ui::Rect;

void drawGridItem(
	const ItemGridFrame& frame,
	ItemIcons& icons,
	Font& small,
	const PlacedItem& p,
	const ItemRow* row,
	bool rim
) {
	const Rect r = gridRect(frame.grid, frame.cell, p.x, p.y, p.cells);
	const bool hovered = frame.pointer && frame.held == nullptr && r.contains(frame.x, frame.y);
	constexpr const ui::Palette& ON_PICTURE = ui::DARK_WOOD_PALETTE; // birch's mark, made for linen, would hide it
	if (hovered && rim)
		ui::fillRect(r, ON_PICTURE.hover, ON_PICTURE.hover, ON_PICTURE.hoverAlpha);
	else if (hovered)
		ui::hoverFill(r);
	if (row != nullptr)
		icons.draw(*row, r, 1.f, p.item.broken ? ItemIcons::BROKEN_TINT : ItemIcons::WHOLE);
	if (hovered && rim)
		ui::strokeRect(r, ui::palette().ink, 0.6f, 1.5f);
	if (!p.item.identified)
		ItemIcons::unknownMark(r, small);
	if (p.item.coat.on())
		ItemIcons::coatMark(r, p.item.coat);
}

void drawDropCells(const Rect& r, bool fits) {
	const ui::Color colour = fits ? ui::HEALTH_FULL : ui::ORNAMENT_RED;
	ui::fillRect(r, colour, colour, 0.25f);
	ui::strokeRect(r, colour, 0.8f, 1.5f);
}

void drawHeldItem(const ItemGridFrame& frame, ItemIcons& icons, const ItemRow& row) {
	const HeldItem& held = *frame.held;
	const float w = static_cast<float>(held.cells.w) * frame.cell, h = static_cast<float>(held.cells.h) * frame.cell;
	const float left = frame.x - (static_cast<float>(held.grabX) + 0.5f) * frame.cell;
	const float top = frame.y + (static_cast<float>(held.grabY) + 0.5f) * frame.cell;
	ui::beginShapes();
	icons.draw(row, {left, top - h, w, h});
}
