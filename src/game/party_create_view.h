#ifndef PARTY_CREATE_VIEW_H
#define PARTY_CREATE_VIEW_H

// The party creation screen (plan party-create) before the game: the four characters' cards (portrait, name, class),
// the shown one's class, sex, attributes and skills, Accept and Reset. Its state, layout and clicks are GL-free
// (src/rules/party_create.h); this draws them with the ui parts (ui_draw.h) on the 160 x 100 canvas.

#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/party_create.h"
#include <array>

// What the screen shows this frame.
struct PartyCreateFrame {
	const PartyTables* tables = nullptr;
	const PartyCreation* creation = nullptr;
	bool pointer = false; // the pointer on the canvas at x, y
	float x = 0.f, y = 0.f;
};

class PartyCreateView {
  public:
	// Over the whole resX x resY window. Its textures go with it: destroy it before the GL context.
	void draw(const PartyCreateFrame& frame, int resX, int resY, int now);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	std::array<Texture, PORTRAITS> portraits_;
	bool loaded_ = false;

	void card(const PartyCreateFrame& frame, const CreationCard& card, int member, int now);
	void details(const PartyCreateFrame& frame, const PartyCreationLayout& layout);
	void attributes(const PartyCreateFrame& frame, const PartyCreationLayout& layout);
	void skills(const PartyCreateFrame& frame, const PartyCreationLayout& layout);
	// A small tile with one sign on it ("<", "+").
	void button(const PartyCreateFrame& frame, const ui::Rect& r, const char* sign, bool enabled);
};

#endif
