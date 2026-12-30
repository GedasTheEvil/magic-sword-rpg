#ifndef ITEM_INFO_VIEW_H
#define ITEM_INFO_VIEW_H

// An item's info box (plan item-info-box, MM8's layout), drawn by every screen that shows items (the character's, a
// shop's page, an open chest) while the right button is held on one: a wide box over the screen's middle, left the
// item's whole picture (never a folded one), right its gold name, its type and numbers, the smaller texts, its value
// and its state in red. The words: itemInfoBox (rules/character_screen.h); the places: ui::itemInfoLayout.

#include "item_icons.h"
#include "../core/ui_layout.h"
#include "../render/font.h"
#include "../rules/character_screen.h"
#include "../world/tables_fwd.h"

// The box's own fonts, smaller than the screens' (plan item-info-box); drawItemInfo loads them at the first box, and
// again once the UI font changed.
struct ItemInfoFonts {
	Font name;
	Font line; // the type, the numbers, the value
	Font text; // the hints, the description, what is read
	int generation = -1; // ui::bodyFontGeneration() of the last load
};

// What the skill's box (skill_info_view.h) shares: the fonts, loaded when needed, and the panel with its shadow, field
// and rim, between shapes.
void loadInfoFonts(ItemInfoFonts& fonts);
void drawInfoFrame(const ui::Rect& page, const ui::Rect& field);

// Over everything on the 160 x 100 canvas, between shapes; nothing while the right button is not held for info.
void drawItemInfo(
	ItemInfoFonts& fonts,
	ItemIcons& icons,
	ItemPictures& pictures,
	const Tables& tables,
	const ItemRow& row,
	bool broken,
	const ItemInfoBox& box
);

#endif
