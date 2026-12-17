#ifndef LINK_SCREENS_H
#define LINK_SCREENS_H

// The screens a link or a person opens (plans map-links, village-npcs, village-walkers): a building's screen behind
// its door (its name, its people's portraits; a click on one shows their greeting and topics, a topic's tile its
// text), the talk box of a walker in the street (their portrait, name, greeting and topics, a box over the view) and
// the travel prompt at a region's edge ("Travel to X? It takes N days.", Yes, No). A quest giver (plan village-quests)
// has a tile per quest after the topics; taking it goes the quest a step on (src/rules/quests.h). A teacher (plan
// knowledge) offers their knowledge under the greeting and a "Learn X" tile; taking it learns it (the message line says
// so, or why not).
// All hold the party still. The layouts are GL-free (src/core/dialog_layout.h); this draws them with the ui parts
// (ui_draw.h) and reads their keys and clicks. A right-click on a portrait: who they are.

#include "screen.h"
#include "../core/dialog_layout.h"
#include "../core/rng.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../world/links.h"
#include "../world/tables.h"
#include "../world/talk.h"
#include <SDL3/SDL_events.h>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

class LinkScreens : public Screen {
  public:
	// The people and what they say (the game's tables), read when a screen opens.
	void setPeople(const Tables* tables, const std::map<std::string, Talk>* talk);
	// The party who learns from a teacher (plan knowledge: `selected` learns, plan knowledge-per-person) and takes
	// quests (plan village-quests: `selected` gets a reward's item first).
	void setParty(Party* party, const PartyTables* tables, const int* selected = nullptr);
	void openBuilding(const std::string& id);
	// A walker's talk box (plan village-walkers).
	void openTalk(const NpcRow& person);
	void askTravel(const Trip& trip);
	[[nodiscard]] bool open() const { return kind_ != Kind::None; }
	[[nodiscard]] bool travelPrompt() const { return kind_ == Kind::Travel; }
	// A building's screen: it takes the window above the party bar (plan full-screen-screens).
	[[nodiscard]] bool fullScreen() const override { return kind_ == Kind::Building; }
	// What shows, for the scenarios: "building", "talk", "travel", "" closed.
	[[nodiscard]] const char* shown() const;
	// The person picked (talked to), or null.
	[[nodiscard]] const NpcRow* person() const;
	// The topic shown (its id; a quest's tile: the quest's id), or empty: the greeting.
	[[nodiscard]] std::string topic() const;
	// An event while open: Escape (and N) close it; on the prompt Enter, F, Space and Y take Yes; a click a person, a
	// topic or an option; the right button holds a portrait's info. The trip when the prompt's Yes is taken.
	std::optional<Trip> handle(const SDL_Event& event, int windowW, int windowH);
	// Option `option` taken (0: the first): a topic shows its text, a quest's tile its step's, a Learn tile learns,
	// Leave closes; the prompt's Yes gives its trip.
	std::optional<Trip> choose(int option);
	// Over the frame in a resX x resY window; `mouse` (for the hover) in window points of a windowW x windowH window.
	void draw(int resX, int resY, std::optional<ui::Point> mouse, int windowW, int windowH);

	// As a Screen (src/game/screen.h): it takes every event, a trip chosen goes to the context.
	[[nodiscard]] bool isOpen() const override { return open(); }
	void close() override { kind_ = Kind::None; }
	[[nodiscard]] const char* name() const override { return shown(); }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override { draw(c.resX, c.resY, c.pointerAt(), c.windowW, c.windowH); }
	[[nodiscard]] bool needsPointer() const override { return true; }

  private:
	enum class Kind : std::uint8_t { None, Building, Talk, Travel };
	Kind kind_ = Kind::None;
	const Tables* tables_ = nullptr;
	const std::map<std::string, Talk>* talk_ = nullptr;
	Party* party_ = nullptr;
	const PartyTables* partyTables_ = nullptr;
	const int* selected_ = nullptr;
	std::string title_, text_;
	std::vector<const NpcRow*> people_;
	int picked_ = -1; // in people_
	int topic_ = -1; // the option shown: one of the picked one's topics or quests
	std::string greeting_;
	std::string said_; // the shown option's text
	std::vector<const QuestRow*> quests_; // the picked one's (plan village-quests)
	std::vector<std::string> options_; // the topics, the quests, the Learn tiles, Leave
	Trip trip_;
	Rng rng_{7}; // a pool line's pick
	Font titleFont_, heading_, body_, small_;
	int fontGeneration_ = -1;
	std::map<std::string, Texture> portraits_; // by portrait id

	[[nodiscard]] const Talk* talkOf(const NpcRow& person) const;
	void pick(int person);
	void setOptions();
	int portrait(const std::string& id);
	[[nodiscard]] ui::TalkLayout talkLayout() const;
	[[nodiscard]] ui::DialogLayout promptLayout() const;
	void drawPrompt(const ui::DialogLayout& l, int hovered);
	void drawPeople(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption);
};

#endif
