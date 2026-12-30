#ifndef LINK_SCREENS_H
#define LINK_SCREENS_H

// The screens a link or a person opens (plans map-links, village-npcs, village-walkers): a building's screen behind
// its door (plan building-screen, drawn by building_view.cpp: the picture of its inside, right of it the action bar
// with its name, its people's portraits and the buttons, what is said in a box over the picture), the talk box of a
// walker in the street (their portrait, name, greeting and tiles, a box over the view) and the travel prompt at a
// region's edge
// ("Travel to X? It takes N days.", Yes, No). In a building the first person is picked and says nothing by themselves,
// but for a few (greetsFirst); a click on a portrait picks them and shows their greeting. Which tiles show, in which
// order, and what taking one does is the rules' (src/rules/talk_options.h, plan talk-options): this draws the list and
// passes the picked tile on. "Learn skills" opens the lessons, Trade the shop's page (shop_page.h, plan village-shops:
// its wares on the shelf, or the selected character's pack to sell from or have identified): submenus with Back above
// Leave; Escape and the use keys go back from them, else leave. 1 to 4 and the party bar's portraits pick who learns or
// trades. Tiles that do not fit go on pages (plan talk-tiles-fit): More or the wheel over the tiles turns them; the
// page stays while its tiles are taken, a new talk or another person starts at the first. A quest's tile has the
// scroll, a tile that takes gold the coin (plan talk-tile-icons); one the selected character cannot take now is greyed,
// its title says why, a price the purse is short of in red.
// A stable (plan coach) has a tile for the coach of the clock's weekday (plan coach-schedules), whoever is picked;
// taking it gives its trip. On a day with none its text is "No coach leaves today.".
// All hold the party still. The layouts are GL-free (src/core/dialog_layout.h); this draws them with the ui parts
// (ui_draw.h) and reads their keys and clicks. A right-click on a portrait: who they are.

#include "item_info_view.h"
#include "screen.h"
#include "shop_page.h"
#include "../core/dialog_layout.h"
#include "../core/paths.h"
#include "../core/rng.h"
#include "../core/scenario_script.h"
#include "../render/font.h"
#include "../render/icon_textures.h"
#include "../render/textures.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../rules/party_names.h"
#include "../rules/skill_info.h"
#include "../rules/talk_options.h"
#include "../world/game_time.h"
#include "../world/links.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <SDL3/SDL_events.h>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class LinkScreens : public Screen {
  public:
	// The people and what they say (the game's tables), read when a screen opens.
	void setPeople(const Tables* tables, const std::map<std::string, Talk>* talk);
	// The party who learns from a teacher (plan knowledge: `selected` learns, plan knowledge-per-person) and takes
	// quests (plan village-quests: `selected` gets a reward's item first). `rng`: a pool line's pick (the game's,
	// GameState::talkRng; null: the first line).
	void setParty(Party* party, const PartyTables* tables, const int* selected = nullptr, Rng* rng = nullptr);
	// Who trades in a shop (plan village-shops): 1 to 4 or a click on the party bar's portrait asks for that one.
	void setSelect(std::function<void(int)> select) { select_ = std::move(select); }
	// The clock whose weekday picks a stable's coach (plan coach-schedules).
	void setClock(const GameTime* time) { time_ = time; }
	// Whose land the party is in (GameState::faction, plan reputation): its prices, donations, quests; its tax on the
	// lessons (GameState::tax, plan lesson-prices).
	void setLand(const std::string* faction, const int* tax) {
		faction_ = faction;
		tax_ = tax;
	}
	// The folder of the map the party is on (GameState::mapDir): where a follower stays (plan hirelings).
	void setMap(const std::string* mapDir) { mapDir_ = mapDir; }
	// A yes or no question over the view (plan hirelings: send a hired helper home?): Yes calls `yes`.
	void ask(std::string title, std::string question, std::function<void()> yes);
	// Passes minutes on the clock: a rented room's night (plan tavern-bed), a steam bath (plan pirtis).
	// Who keeps a building the party had built (plan map-stages; empty: everyone npcs.tsv puts there).
	void setCraftsman(std::function<std::string(const std::string&)> of) { craftsman_ = std::move(of); }
	// Where the month's bounty comes to stand (plan monthly-bounties).
	void setBountyPlace(FindBountyPlace find) { bountyPlace_ = std::move(find); }
	// The steward's desk (plan fort-buildings): the fort's plots where the party is; `built`: one of them changed;
	// `storage`: his storage chest opens.
	void setFort(
		std::function<FortDesk()> desk,
		std::function<void(const std::string&)> built,
		std::function<void()> storage
	) {
		fortDesk_ = std::move(desk);
		built_ = std::move(built);
		storage_ = std::move(storage);
	}
	void setPassTime(std::function<void(double)> passTime) { passTime_ = std::move(passTime); }
	// Which of the options, over the view, `none` the last tile (plan magic-master: where to?): `pick` gets its number.
	void askWhich(
		std::string title,
		std::string question,
		std::vector<std::string> options,
		std::string none,
		std::function<void(int)> pick
	);
	void openBuilding(const std::string& id);
	// A walker's talk box (plan village-walkers).
	void openTalk(const NpcRow& person);
	// The same, the quest's tile taken at once: a quest follower speaks up (plan fort-steward).
	void openQuest(const NpcRow& person, const std::string& quest);
	void askTravel(const Trip& trip, const std::string& place);
	[[nodiscard]] bool open() const { return kind_ != Kind::None; }
	[[nodiscard]] bool travelPrompt() const { return kind_ == Kind::Travel; }
	// A building's screen: it takes the window above the party bar (plan full-screen-screens).
	[[nodiscard]] bool fullScreen() const override { return kind_ == Kind::Building; }
	// What shows, for the scenarios: "building", "talk", "travel", "ask", "" closed.
	[[nodiscard]] const char* shown() const;
	// The person picked (talked to), or null.
	[[nodiscard]] const NpcRow* person() const;
	// The topic shown (its id; a quest's tile: the quest's id; a shop's page: buy, sell or identify), or empty: the
	// greeting.
	[[nodiscard]] std::string topic() const;
	// Option `option` taken (0: the first): a topic shows its text, a quest's tile its step's, a Learn tile learns,
	// Trade opens the shop's page (its tiles: Buy, Sell, Identify, Back), Buy food buys it, Leave closes; the prompt's
	// Yes and a coach's tile give their trip.
	std::optional<Trip> choose(int option);
	// The talk's tile page shown, 1 to talkPages() (plan talk-tiles-fit); 0 when closed or on a shop's page.
	[[nodiscard]] int talkPage() const;
	[[nodiscard]] int talkPages() const;
	// The lines the talk's text is scrolled by (plan house-text-overflow), 0 at its top and on the other screens.
	[[nodiscard]] int talkScroll() const;
	// What a script can click by its name (plan scenario-click-tile): the talk's tiles, those on its other pages too, a
	// building's people, a shop page's tiles, the prompt's Yes and No; empty when closed.
	[[nodiscard]] std::vector<script::Tile> tiles(int windowW, int windowH);

	// As a Screen (src/game/screen.h): it takes every event, a trip chosen goes to the context.
	[[nodiscard]] bool isOpen() const override { return open(); }
	void close() override { kind_ = Kind::None; }
	[[nodiscard]] const char* name() const override { return shown(); }
	// An event while open: Escape (and N) close it (a shop's page: back to the talk); on the prompt Enter, F, Space and
	// Y take Yes; a click a person, a topic, an option, a ware or an item of the pack; the wheel over the tiles turns
	// their page, over the text scrolls it; the right button holds the info of what is under the pointer. A trip when
	// the prompt's Yes or a coach is taken goes to the context.
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	// A building's: the picture of its inside (plan building-screen).
	void drawGround(const ScreenContext& c) override;
	// Over the frame; the pointer (for the hover) from the context.
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }

  private:
	enum class Kind : std::uint8_t { None, Building, Talk, Travel };
	Kind kind_ = Kind::None;
	// The picked one's shop and its page (plan village-shops), open over the talk.
	ShopPage shop_;
	std::function<void(int)> select_;
	const Tables* tables_ = nullptr;
	const std::map<std::string, Talk>* talk_ = nullptr;
	Party* party_ = nullptr;
	const PartyTables* partyTables_ = nullptr;
	const int* selected_ = nullptr;
	const GameTime* time_ = nullptr;
	const std::string* faction_ = nullptr;
	const int* tax_ = nullptr;
	std::function<std::string(const std::string&)> craftsman_;
	const std::string* mapDir_ = nullptr;
	FindBountyPlace bountyPlace_;
	std::function<FortDesk()> fortDesk_;
	std::function<void(const std::string&)> built_;
	std::function<void()> storage_;
	std::function<void(int)> answer_; // the prompt's options but the last, when it is no journey (ask, askWhich)
	std::string title_, text_;
	const BuildingRow* building_ = nullptr; // the screen's, for its coaches (plan coach); null: none
	std::vector<const NpcRow*> people_;
	int picked_ = -1; // in people_
	TalkMenu menu_ = TalkMenu::Main; // or behind "Learn skills", or one of the steward's
	std::string plot_; // the one his menu is at (plan fort-buildings)
	std::string menuText_; // his menu's
	std::string greeting_; // written anew with the tiles (setOptions): the offers' prices are the selected one's
	unsigned greetingPick_ = 0; // the line of a pool drawn as they were picked
	bool greeted_ = false; // it shows: a walker's always, in a building after a click on them (or greetsFirst)
	std::vector<TalkOption> choices_; // the talk's tiles (talkOptions), Leave last
	std::optional<TalkOption> shown_; // the topic or quest shown, its text said_; none: the greeting
	std::string said_;
	std::vector<std::string> options_; // the tiles' titles: the talk's, the shop page's or the prompt's
	int page_ = 0, pages_ = 1; // the talk's tile page and how many (plan talk-tiles-fit), as last laid out
	int scroll_ = 0; // the text's lines scrolled by (plan house-text-overflow); another text starts at the top
	Trip trip_;
	std::function<void(double)> passTime_;
	Rng* rng_ = nullptr; // a pool line's pick (GameState::talkRng)
	Font titleFont_, heading_, body_, small_;
	ItemInfoFonts infoFonts_;
	std::optional<SkillInfoBox> pointedSkill_; // this frame's pointed lesson tile's, drawn over the rest
	int fontGeneration_ = -1;
	std::map<std::string, Texture> portraits_; // by portrait id
	Texture picture_; // the open building's, kept till another one's
	std::string pictureName_;
	IconTextures icons_{MEDIA_DIR "textures/ui/icons"}; // the tiles' (plan talk-tile-icons)

	[[nodiscard]] const Talk* talkOf(const NpcRow& person) const;
	// The picked one, their talk and shop (talk_options.h).
	[[nodiscard]] Talker talker() const;
	[[nodiscard]] bool ready() const; // the party and the tables are set
	void pick(int person);
	void setOptions();
	void addCoaches(); // the building's coach tile, before Leave
	// The building's ride today, open to the party, or null (plans coach-schedules, travel-locks).
	[[nodiscard]] const CoachRoute* todaysCoach() const;
	// The text of the field (the greeting, a topic's answer, an empty building's) in wrapped lines, and per line
	// whether it starts a paragraph (plan house-text-overflow).
	struct TextLines {
		std::vector<std::string> lines;
		std::vector<bool> paragraph;
	};
	[[nodiscard]] const std::string& shownText() const; // empty: none
	[[nodiscard]] TextLines textLines(float width) const;
	[[nodiscard]] float textWidth(const ui::TalkLayout& l) const; // what its lines wrap at
	[[nodiscard]] std::string textHeading() const; // who says it, or empty
	[[nodiscard]] ui::TalkTextView textView(const ui::Rect& field, const TextLines& text) const;
	void scrollText(const ui::TalkLayout& l, float wheel);
	void drawText(const ui::TalkLayout& l);
	std::optional<Trip> chooseTalk(int option);
	void toMenu(TalkMenu menu);
	std::optional<Trip> tookTile(const TalkOption& picked, const TalkAct& done);
	std::optional<Trip> take(const SDL_Event& event, const ScreenContext& c);
	[[nodiscard]] int member() const;
	[[nodiscard]] int shownOption() const; // in choices_, or -1
	[[nodiscard]] ShopDeal deal() const;
	int portrait(const std::string& id);
	void loadFonts();
	// The talk's or the shop page's layout; the talk's page kept in range (a page gone: the last).
	[[nodiscard]] ui::TalkLayout talkLayout(int resX, int resY);
	[[nodiscard]] ui::TalkLayout buildingLayout(const ui::Rect& area);
	[[nodiscard]] bool inSubmenu() const; // a shop's page, the lessons or a steward's menu: Back stands before Leave
	[[nodiscard]] const NpcRow& cardPerson(size_t card) const; // whose portrait card `card` shows
	[[nodiscard]] std::string tileTitle(const ui::TalkLayout& l, size_t tile) const;
	// The talk's option a tile takes; null: More, a shop page's.
	[[nodiscard]] const TalkOption* tileOption(const ui::TalkLayout& l, size_t tile) const;
	void drawTileIcon(const ui::Rect& tile, const TalkOption& option);
	void drawTileTitle(const ui::Rect& tile, const std::string& title, const TalkOption* option, bool shown);
	[[nodiscard]] ui::DialogLayout promptLayout() const;
	void drawPrompt(const ui::DialogLayout& l, int hovered);
	void drawFaces(const ui::TalkLayout& l, int hoveredPerson);
	void drawTiles(const ui::TalkLayout& l, int hoveredOption);
	void drawTalkBox(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption);
	void drawBuilding(const ui::TalkLayout& l, int hoveredPerson, int hoveredOption, ui::Point pointer);
};

#endif
