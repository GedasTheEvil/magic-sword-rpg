#ifndef ITEM_ICONS_H
#define ITEM_ICONS_H

// The items' inventory pictures (media/textures/inventory/<picture>.png) as the screens draw them: in the character's
// grid and on its doll (plan inventory-screen), on a shop's shelf and in a pack on its page (plan village-shops); a
// rune item's signs in its info box (plan letters-runes). Loaded at their first use; destroy it before the GL context.

#include "../render/font.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/item.h"
#include "../world/tables_fwd.h"
#include <map>
#include <string>

class ItemIcons {
  public:
	// Its picture's texture, whole (the doll's, the info box's); 0 when it cannot be read.
	[[nodiscard]] int texture(const ItemRow& item);
	// Its grid picture's (a foldable item's folded one, plan foldable-items); 0 when it cannot be read.
	[[nodiscard]] int gridTexture(const ItemRow& item);
	// Its grid picture over `r` (a field where it has none).
	static constexpr ui::Color WHOLE{1.f, 1.f, 1.f};
	static constexpr ui::Color BROKEN_TINT{1.35f, 0.42f, 0.36f}; // a broken item, red (plan repair-skill)
	void draw(const ItemRow& item, const ui::Rect& r, float alpha = 1.f, ui::Color tint = WHOLE);
	// A rune item's signs for its info box (plan letters-runes; ui::info): none for an item without signs.
	[[nodiscard]] ui::InfoSigns signs(const Tables& tables, const ItemRow& item);
	// The "?" in the top right corner of an unidentified item (plan unidentified-items), in `small`; between shapes.
	static void unknownMark(const ui::Rect& r, Font& small);
	// A drop of the oil's colour in the top left corner of a coated weapon (plan weapon-oils); between shapes.
	static void coatMark(const ui::Rect& r, const Coat& coat);

  private:
	std::map<std::string, Texture> pictures_; // by file
	std::map<std::string, std::string> gridFiles_; // itemGridPictureFile's by item id: it asks the disk
	[[nodiscard]] int load(const std::string& path);
	std::map<std::string, Texture> signs_; // the rune signs' pictures by id (RUNE_SIGNS_FOLDER), loaded at first use
};

#endif
