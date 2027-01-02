#ifndef PARTY_HUD_H
#define PARTY_HUD_H

// The party bar over the 3D view (plan party-ui, design.md UI): four portraits (plan portraits: the face by the worst
// condition, hurt for a moment after a hit) with their health and mana bars and worst condition, the selected one
// framed, the spellbook button, the compass and the minimap, the sundial (plans time-of-day, calendar); the message
// line above it;
// the spellbook screen the button opens. Its layout is GL-free (ui::partyBar, ui_layout.h); this draws it with the ui
// parts (ui_draw.h).

#include "../core/ui_layout.h"
#include "portrait_pictures.h"
#include "spellbook_view.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../rules/game_state.h"
#include "../rules/portrait.h"
#include "../world/calendar.h"
#include "../world/explored.h"
#include "../world/game_time.h"
#include "../world/minimap.h"
#include "../world/monster_row.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// The minimap's picture: the tones around the party, sampled again once it moved a cell; the decor and monsters as
// dots where they stand.
struct MinimapView {
	MinimapArea area;
	std::vector<MapTone> tones;
	std::vector<ui::Point> decor, monsters; // world x, z
	std::vector<ui::Point> shownDecor; // of decor, not what stands behind a shut secret door (plan traps-secret-doors)
	std::vector<ui::Point> peaceful, corpses; // Far Sight's (plan magic-normal-spells): from master, from expert
	std::vector<ui::Point> traps, secrets; // a grandmaster's (plan traps-secret-doors)
	// Samples the region (or the indoor map) again when (x, z) left the sampled square's middle cell.
	// `step`: its zoom (MINIMAP_STEPS); what the party has not `seen` stays blank on a wide one (plan minimap-zoom).
	void follow(const Region& region, const ExploredGrid* seen, int step, float x, float z);
	void follow(
		const IndoorMap& map,
		const Tables& tables,
		const ExploredGrid* seen,
		int step,
		float x,
		float z,
		float feet
	);

  private:
	[[nodiscard]] bool fresh(int step, float x, float z) const;
	void dropUnseen(const ExploredGrid* seen);
};

// What the bar shows this frame.
struct PartyHudFrame {
	const PartyTables* tables = nullptr;
	const GameState* game =
		nullptr; // the party, the selected one, where it stands and looks, the clock, the hurt faces
	const MinimapView* minimap = nullptr;
	const Tables* data = nullptr; // the spells' rows: the buffs' icons (plan magic-normal-spells)
	bool pointer = false; // the mouse is a pointer (the fixed camera mode): pointerX, pointerY on the bar's canvas
	float pointerX = 0.f, pointerY = 0.f;
	bool spellbook = false; // the spellbook screen open
	bool notes = false; // the notes' screen open (plan party-notes)
	bool zooms = false; // the party reads maps: the minimap's zoom works (plan minimap-zoom)
	int zoomStep = 0; // the step shown (MINIMAP_STEPS)
	bool screenInfo = false; // a screen with its own info boxes open (the character's, the spellbook, the rest screen)
	// The fight (plan monster-combat): per character the share of its recovery left (its portrait greys), the one
	// who acted last and when (its frame flashes), the fade of the whole party down (0 to 1, black), the free look's
	// crosshair.
	std::array<float, PARTY_SIZE> recovering{};
	int acted = -1, actedAt = -1;
	float fade = 0.f;
	float glare = 0.f; // the sun's glare over the view, 0 to 1 (plan weather-sunlight), in glareColour
	ui::Color glareColour{1.f, 1.f, 1.f};
	bool crosshair = false;
	std::string look; // the right button held on the view: what is there, by the pointer (plan classic-mouse-mode)
	// The turn mode (plan turn-mode): its banner over the view (empty: off) and the character whose turn waits (its
	// portrait marked; -1 none).
	std::string banner;
	int turn = -1;
	int steps = -1; // the party's walk phase: the steps left of TurnTuning::WALK_STEPS (pips under the banner); -1 none
	// The months' names and whether the party knows the calendar (plan calendar): the time told exactly (hh:mm, the
	// date) or roughly (the part of the day, the month's part).
	const std::vector<MonthRow>* months = nullptr;
	const std::vector<WeekdayRow>* weekdays = nullptr; // plan weekdays
	bool calendar = false;
};

// The sky in r (plans time-of-day, calendar): looking south, the sky in the hour's colours over a strip of ground, the
// sun where it stands on `dayOfYear` at `minuteOfDay` (east left, high in summer, low in winter), the moon across the
// sky from it. The rest screen's; between beginShapes and the next text.
void drawSky(const ui::Rect& r, int dayOfYear, double minuteOfDay);
// The minimap's colour of a tone (the map screen's too, plan map-screen).
[[nodiscard]] ui::Color toneColour(MapTone tone);
// The party's arrow at (x, y), `length` from its middle to its tip, turned to the camera's yaw, north up. Between
// beginShapes and the next text.
void drawPartyArrow(float x, float y, float length, float yawDeg);

class PartyHud {
  public:
	// `seed`: the portraits' idle motion (plan living-portraits), the same one the same blinks.
	explicit PartyHud(std::uint64_t seed) : idle_(seed) {}
	// Draws it over the frame in a resX x resY window; GL state as the 3D view left it (depth test off while it draws).
	// Its textures go with it: destroy it before the GL context.
	void draw(const PartyHudFrame& frame, int resX, int resY, int now);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
	// Its pictures (tools/textures/ui.py painted the first ones), loaded at the first draw: the condition icons (a row
	// in CONDITION_NAMES' order); the portraits by portrait and expression at their first use.
	Texture conditionIcons_;
	// food, gold (plan hud-icons-rendered), the spellbook button's (plan hud-spellbook-rendered)
	IconTextures barIcons_{MEDIA_DIR "textures/ui/icons"};
	IconTextures potionIcons_{MEDIA_DIR "textures/inventory"}; // a potion's buff (plan alchemy-elements)
	IconTextures spellIcons_{SPELL_ICONS_DIR}; // the buffs' (plan magic-normal-spells)
	PortraitPictures portraits_;
	IconTextures people_{MEDIA_DIR "textures/npcs"}; // the hired help's
	IdleFaces idle_; // plan living-portraits
	bool loaded_ = false;
	void load();

	void updateIdle(const PartyHudFrame& frame, int now);
	void portrait(const PartyHudFrame& frame, const ui::PortraitSlot& slot, int member, int now);
	void hirelings(const ui::PartyBarLayout& layout, const PartyHudFrame& frame); // plan hirelings
	// A button of the bar: its picture over its key, red while its screen is open.
	void barButton(const ui::Rect& at, const char* icon, const char* key, bool open, const PartyHudFrame& frame);
	void compass(const ui::Rect& r, float yawDeg);
	void minimap(const ui::Rect& r, const PartyHudFrame& frame);
	void zoom(const ui::PartyBarLayout& layout, const PartyHudFrame& frame); // plan minimap-zoom
	void counts(const ui::PartyBarLayout& layout, const PartyHudFrame& frame);
	void sundial(const ui::PartyBarLayout& layout, const PartyHudFrame& frame);
	void messageLine(const ui::Rect& r, int now);
	void banner(const ui::Rect& message, const std::string& text, int steps); // plan turn-mode
	// The party's buffs as icons over the view's top left; a character's along its portrait's top (plan
	// magic-normal-spells).
	void buffs(const PartyHudFrame& frame, float canvasW);
	void memberBuffs(const PartyHudFrame& frame, const ui::PortraitSlot& slot, const Character& c);
};

#endif
