#ifndef ITEM_ICONS_H
#define ITEM_ICONS_H

// The items' inventory pictures (media/textures/inventory/<picture>.png) as the screens draw them: in the character's
// grid and on its doll (plan inventory-screen), on a shop's shelf and in a pack on its page (plan village-shops).
// Loaded at their first use; destroy it before the GL context.

#include "../render/font.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../world/tables.h"
#include <map>
#include <string>

class ItemIcons {
  public:
	// Its picture's texture; 0 when it cannot be read.
	[[nodiscard]] int texture(const ItemRow& item);
	// Its picture over `r` (a field where it has none).
	void draw(const ItemRow& item, const ui::Rect& r, float alpha = 1.f);
	// The "?" in the top right corner of an unidentified item (plan unidentified-items), in `small`; between shapes.
	static void unknownMark(const ui::Rect& r, Font& small);

  private:
	std::map<std::string, Texture> pictures_; // by item id
};

#endif
