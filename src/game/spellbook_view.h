#ifndef SPELLBOOK_VIEW_H
#define SPELLBOOK_VIEW_H

// The spellbook screen's picture (plan magic-normal-spells, design.md Magic; MM6's look): the page of
// src/rules/spellbook_page.h drawn on the full screen's ground: the parchment, the school's picture, its known spells'
// pictures with their names (the hovered one in full colour, the others grey at 0.75), the bookmarks (a hovered one
// names its school), the Quick spell and Close buttons, and on a held right button the spell's info box (MM6's).

#include "../core/paths.h"
#include "../render/font.h"
#include "../render/icon_textures.h"
#include "../rules/character.h"
#include "../rules/party_names.h"
#include "../world/tables_fwd.h"
#include <string>

// The spells' pictures (a spell's icon, school_<school>, book).
inline constexpr const char* SPELL_ICONS_DIR = MEDIA_DIR "textures/spells";

struct SpellbookViewFrame {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	const Character* character = nullptr; // null: no one can act
	int tab = 0; // the school shown, among the character's
	bool setting = false; // the Quick spell button pressed: a click on a spell sets it
	bool pointer = false; // x, y on the 160 x 100 canvas
	float x = 0.f, y = 0.f;
};

class SpellbookView {
  public:
	// The 160 x 100 canvas over a resX x resY window; its textures go with it (destroy it before the GL context).
	void draw(const SpellbookViewFrame& frame, int resX, int resY);

  private:
	void spellInfo(const SpellbookViewFrame& frame, const SpellRow& spell);
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	IconTextures icons_{SPELL_ICONS_DIR};
};

#endif
