#ifndef CHARACTER_VIEW_H
#define CHARACTER_VIEW_H

// The character's screen (plan inventory-screen): MM7's layout on the full screen's ground above the party bar (plan
// full-screen-screens: no 3D view; the bar's portraits stay drop targets): the inventory grid with the buttons under
// it, and MM6's paper doll: the room (media/textures/doll/room.png), the portrait's figure and fist
// (media/textures/doll/<n>/), the worn items' pictures (media/textures/inventory/) on it, and the item the pointer
// drags. Its layout, layers, hit tests and drops are GL-free (src/rules/character_screen.h); this draws them with the
// ui parts (ui_draw.h).

#include "item_icons.h"
#include "item_info_view.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/character_screen.h"
#include <map>
#include <string>
#include <utility>

// What the screen shows this frame.
struct CharacterViewFrame {
	const Tables* tables = nullptr;
	const PartyTables* partyTables = nullptr;
	const Party* party = nullptr;
	int shown = 0; // the character
	CharacterPage page = CharacterPage::Inventory; // left of the doll: the grid, the Stats, Skills or Awards page
	const HeldItem* held = nullptr; // the item dragged, none: null
	bool pointer = false; // the mouse is a pointer: x, y on the 160 x 100 canvas
	float x = 0.f, y = 0.f;
	ItemPictures* pictures = nullptr; // the item pictures' cells and shapes
	double now = 0.0; // game minutes: a coat's time left (plan weapon-oils)
	std::string reputation; // the Stats page's row (reputationText, plan reputation)
	int awardsScroll = 0; // the Awards page's lines scrolled (plan awards-page)
};

class CharacterView {
  public:
	// The 160 x 100 canvas over a resX x resY window; draw it after ui::screenGround and the party bar. Its textures go
	// with it: destroy it before the GL context.
	void draw(const CharacterViewFrame& frame, int resX, int resY);
	// How the Awards page cuts a long line (plan errand-gifts), in the font of the last draw.
	[[nodiscard]] AwardSplit awardSplit() const;

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	ItemInfoFonts infoFonts_;
	ItemIcons icons_; // the item pictures
	// The doll's room, and the figure and fist of each portrait, loaded at their first use.
	Texture room_;
	bool roomLoaded_ = false;
	std::map<std::pair<int, DollPart>, Texture> figures_;

	[[nodiscard]] int dollTexture(int portrait, DollPart part);
	// The worn gloves' fist, drawn over the bare one (plan magic-shop); 0: none worn, or no picture.
	[[nodiscard]] int glovedFist(const Tables& tables, const Character& c);
	std::map<std::string, Texture, std::less<>> gloves_; // by item id
	void doll(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	void buttons(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	void grid(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	// The Stats page in the grid's place (plan character-stats-page).
	void stats(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	// The Skills page in the grid's place (plan character-skills-page).
	void skills(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	// The Awards page in the grid's place (plan awards-page).
	void awards(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	// A page's header: the title left, "Skill points: N" right (N green above 0; none for -1).
	void pageHeader(const ui::Rect& header, const std::string& title, int skillPoints);
	void pointedInfo(const CharacterViewFrame& frame, const CharacterScreenLayout& layout);
	// An item's info box as `c` reads it, while the right button is held (plan item-info-box).
	void itemInfo(const CharacterViewFrame& frame, const Character& c, const Item& item);
};

#endif
