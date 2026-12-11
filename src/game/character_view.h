#ifndef CHARACTER_VIEW_H
#define CHARACTER_VIEW_H

// The character's screen (plan inventory-screen): the paper doll and the inventory grid of one character over the 3D
// view, above the party bar (its portraits stay drop targets), with the item pictures (media/textures/inventory/) and
// the item the pointer drags. Its layout, hit tests and drops are GL-free (src/rules/character_screen.h); this draws
// them with the ui parts (ui_draw.h).

#include "portrait_pictures.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/character_screen.h"
#include <map>
#include <string>

// What the screen shows this frame.
struct CharacterViewFrame {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	const Party* party = nullptr;
	int shown = 0; // the character
	const HeldItem* held = nullptr; // the item dragged, none: null
	bool pointer = false; // the mouse is a pointer: x, y on the 160 x 100 canvas
	float x = 0.f, y = 0.f;
	float dimTop =
		0.f; // the window's height fraction from the bottom left undimmed: the party bar and its message line
	const HurtFaces* faces = nullptr; // its portrait's face by the title (plan portraits)
};

class CharacterView {
  public:
	// The 160 x 100 canvas over a resX x resY window; draw it after the party bar. Its textures go with it: destroy it
	// before the GL context.
	void draw(const CharacterViewFrame& frame, int resX, int resY, int now);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	// An item's picture and its cells, by item id, loaded at its first use.
	struct Picture {
		Texture texture;
		ItemCells cells;
	};
	std::map<std::string, Picture> pictures_;
	PortraitPictures portraits_;

	[[nodiscard]] const Picture& picture(const ItemRow& item);
	void doll(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	void grid(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	void itemPicture(const ItemRow& item, const ui::Rect& r, float alpha = 1.f);
	// The "?" in the top right corner of an unidentified item (plan unidentified-items).
	void unknownMark(const ui::Rect& r);
	void hoverTooltip(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
};

#endif
