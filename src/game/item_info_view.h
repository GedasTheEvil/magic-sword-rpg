#ifndef ITEM_INFO_VIEW_H
#define ITEM_INFO_VIEW_H

// An item's info box (plan item-info-box, MM8's layout), drawn by every screen that shows items (the character's, a
// shop's page) while the right button is held on one: a wide box over the screen's middle, left the item's whole
// picture (never a folded one), right its gold name, its type and numbers, the smaller texts, its value and its state
// in red. The words: itemInfoBox (rules/character_screen.h); the places: ui::itemInfoLayout.

#include "item_icons.h"
#include "../render/font.h"
#include "../rules/character_screen.h"
#include "../world/tables.h"

struct ItemInfoFonts {
	Font* heading = nullptr; // the name
	Font* body = nullptr; // the type, the numbers, the value
	Font* small = nullptr; // the texts
};

// Over everything on the 160 x 100 canvas, between shapes; nothing while the right button is not held for info.
void drawItemInfo(
	const ItemInfoFonts& fonts,
	ItemIcons& icons,
	ItemPictures& pictures,
	const Tables& tables,
	const Item& item,
	const ItemInfoBox& box
);

#endif
