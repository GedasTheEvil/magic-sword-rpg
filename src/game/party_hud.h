#ifndef PARTY_HUD_H
#define PARTY_HUD_H

// The party bar over the 3D view (plan party-ui, design.md UI): four placeholder portraits with their health and mana
// bars and worst condition, the selected one framed, the spellbook button, the compass and the minimap; the message
// line above it; the spellbook screen the button opens. Its layout is GL-free (ui::partyBar, ui_layout.h); this draws
// it with the ui parts (ui_draw.h).

#include "../core/ui_layout.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../world/minimap.h"
#include <array>
#include <string>
#include <vector>

// The portraits' pictures by Character::portrait (plan portraits paints the real ones): until then the placeholders of
// tools/textures/ui.py, media/textures/portraits/<name>.png, eight of its class and sex ones.
constexpr std::array<const char*, PORTRAITS> PORTRAIT_PICTURES = {
	"warrior_male",
	"herbalist_female",
	"seer_male",
	"witch_female",
	"hunter_male",
	"warrior_female",
	"herbalist_male",
	"hunter_female",
};
// Loads them (a missing one keeps its texture empty: drawn as a plain field).
void loadPortraits(std::array<Texture, PORTRAITS>& portraits);

// The minimap's picture: the tones around the party, sampled again once it moved a cell; the decor and monsters as
// dots where they stand.
struct MinimapView {
	MinimapArea area;
	std::vector<MapTone> tones;
	std::vector<ui::Point> decor, monsters; // world x, z
	// Samples the region (or the indoor map) again when (x, z) left the sampled square's middle cell.
	void follow(const Region& region, float x, float z);
	void follow(const IndoorMap& map, const Tables& tables, float x, float z, float feet);

  private:
	[[nodiscard]] bool fresh(float x, float z) const;
};

// What the bar shows this frame.
struct PartyHudFrame {
	const PartyTables* tables = nullptr;
	const Party* party = nullptr;
	int selected = -1;
	float yawDeg = 0.f; // the party's facing (Camera's)
	float x = 0.f, z = 0.f; // where it stands
	const MinimapView* minimap = nullptr;
	bool pointer = false; // the mouse is a pointer (the fixed camera mode): pointerX, pointerY on the bar's canvas
	float pointerX = 0.f, pointerY = 0.f;
	bool spellbook = false; // the spellbook screen open
	bool characterScreen = false; // the character's screen open (plan inventory-screen): it has the tooltips
};

class PartyHud {
  public:
	// Draws it over the frame in a resX x resY window; GL state as the 3D view left it (depth test off while it draws).
	// Its textures go with it: destroy it before the GL context.
	void draw(const PartyHudFrame& frame, int resX, int resY, int now);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	// Its pictures (tools/textures/ui.py painted the first ones), loaded at the first draw: the button's book, the
	// condition icons (a row in CONDITION_NAMES' order), the portraits by Character::portrait.
	Texture spellbookIcon_, conditionIcons_;
	std::array<Texture, PORTRAITS> portraits_;
	bool loaded_ = false;
	void load();

	void portrait(const PartyHudFrame& frame, const ui::PortraitSlot& slot, int member);
	void spellbookButton(const ui::PartyBarLayout& layout, const PartyHudFrame& frame);
	void compass(const ui::Rect& r, float yawDeg);
	void minimap(const ui::Rect& r, const PartyHudFrame& frame);
	void messageLine(const ui::Rect& r, int now);
	void spellbookScreen(const PartyHudFrame& frame, int resX, int resY);
};

#endif
