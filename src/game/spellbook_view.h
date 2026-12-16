#ifndef SPELLBOOK_VIEW_H
#define SPELLBOOK_VIEW_H

// The spellbook screen's picture (plan magic-normal-spells): the page of src/rules/spellbook_page.h drawn with the ui
// parts on the full screen's ground: the title, the school tabs (the shown one red), the spell rows (icon, name, mana;
// greyed when the mana is short), their quick spell tiles (red for the set one), the hint line, the info box of the
// row under a held right button.

#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/character.h"
#include "../rules/party_tables.h"
#include "../world/tables.h"
#include <map>
#include <string>

// The spells' icons (media/textures/spells/<icon>.png), loaded at their first use; 0: none.
class SpellIcons {
  public:
	[[nodiscard]] int texture(const SpellRow& spell);

  private:
	std::map<std::string, Texture> icons_;
};

struct SpellbookViewFrame {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	const Character* character = nullptr; // null: no one can act
	int tab = 0; // the school shown, among the character's
	bool pointer = false; // x, y on the 160 x 100 canvas
	float x = 0.f, y = 0.f;
};

class SpellbookView {
  public:
	// The 160 x 100 canvas over a resX x resY window; its textures go with it (destroy it before the GL context).
	void draw(const SpellbookViewFrame& frame, int resX, int resY);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	SpellIcons icons_;
};

#endif
