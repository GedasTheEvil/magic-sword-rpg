#ifndef EXPLORATION_H
#define EXPLORATION_H

// The game once the world is loaded (plan architecture-game-state, step 6: out of main.cpp): the exploration's input
// (the keys, the clicks on the view and the party bar, the use key; what no open screen takes), the screen stack over
// it, the trips between maps, each frame's update of the party, the fight, the villagers, the movers and the clock,
// and its drawing: the 3D view, the party bar, the screens. main sets it up and runs the loop.

#include "action_sounds.h"
#include "animal_sounds.h"
#include "chest_view.h"
#include "storage_view.h"
#include "fight.h"
#include "key_actions.h"
#include "link_screens.h"
#include "map_view.h"
#include "main_menu_view.h"
#include "monster_info_view.h"
#include "options.h"
#include "party_hud.h"
#include "party_move.h"
#include "party_screens.h"
#include "reach.h"
#include "rest_screen.h"
#include "saves.h"
#include "scenario.h"
#include "screen.h"
#include "soundscape.h"
#include "villagers.h"
#include "world_scene.h"
#include "../audio/sound.h"
#include "../render/sun_open.h"
#include "../rules/game_state.h"
#include "../world/daylight.h"
#include "../world/links.h"
#include "../world/tables_fwd.h"
#include "../world/rule_names.h"
#include "../world/weather.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_events.h>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class GlWindow;

// The party arrives on a map, at the start and after each trip (plan game-state-complete): what its state in
// game.maps says read back. Its monsters and villagers (plans monster-combat, village-walkers): the kills kept, the
// villagers of a map attacked before join the fight at once. Its forage spots (plan foraging): the ones picked there
// before stay picked. Its explored grid (plan map-screen). Its movers are set from it as the map loads (LoadWorld).
void EnterMap(
	GameState& game,
	Fight& fight,
	Villagers& villagers,
	const World& world,
	const Tables& tables,
	std::vector<std::string>& errors
);
// The party leaves the map (a trip; a save game will too): the fight's kills, the forage picks and the movers written
// into its state in game.maps.
void StoreMap(GameState& game, const World& world);

class Exploration {
  public:
	// What it plays on, all set up and loaded by main; they outlive it.
	struct Parts {
		GlWindow& window;
		const Tables& tables;
		const PartyTables& partyTables;
		GameState& game;
		Options& options;
		std::unique_ptr<World>& world;
		Scene& scene;
		std::map<std::string, std::unique_ptr<Shared>>& models;
		std::vector<std::string>& errors;
		Fight& fight;
		Villagers& villagers;
		LinkScreens& links;
		RestScreen& rest;
		PartyHud& hud;
		MoveSounds& sounds;
		Settings& settings; // the Options' (plan main-menu): the mouse's turn; the main menu changes them
		Music& music; // plan map-music: plays on from the title and into the next game
	};
	explicit Exploration(const Parts& parts);

	// What the scenario runner reads and drives (plan scenario-runner).
	[[nodiscard]] Scenario::View scenarioView() const;
	// Before the frame's events.
	void beginEvents();
	// An event: the top screen's if it takes it, else the exploration's; Escape with no screen open opens the main menu
	// (plan main-menu). False: the game ends (the window closed).
	bool handle(const SDL_Event& event);
	// After the frame's events (`frame`: the frames drawn, for --use): the pointer's mode, the trip taken, the update.
	// False: the game ends (the window closed during a trip's loading, the main menu's Exit or New game: newGame, a
	// saved game loaded: takeLoaded).
	bool update(int frame);
	// The game ended for the main menu's New game (plan main-menu): the party's creation comes next.
	[[nodiscard]] bool newGame() const { return menu_.ending() == MenuAction::NewGame; }
	[[nodiscard]] bool menuOpen() const { return menu_.isOpen(); }
	// A building's screen shows (plan building-screen: the FPS overlay leaves its name free).
	[[nodiscard]] bool buildingOpen() const { return !menu_.isOpen() && p_.links.open() && p_.links.fullScreen(); }
	// A saved game to play on (plan game-state-complete; save-load's Load calls it): the game ends after this frame,
	// main plays `state` next (GameEnd::Load).
	void load(std::unique_ptr<GameState> state) { loaded_ = std::move(state); }
	[[nodiscard]] std::unique_ptr<GameState> takeLoaded() { return std::move(loaded_); }
	// The frame in a w x h window (pixels).
	void draw(int w, int h);

  private:
	[[nodiscard]] Indoors* indoors() const;
	[[nodiscard]] Outdoors* outdoors() const;
	[[nodiscard]] ScreenContext screenContext() const;
	[[nodiscard]] FightParty fightParty() const;
	[[nodiscard]] PartySpot partySpot() const;
	[[nodiscard]] RestContext restContext();
	void select(int wanted);
	void talkTo(int walker);
	// What each kind of thing says of its things (plan reach-targets; reach.cpp), in ReachKind's order.
	static const std::array<ReachTarget, REACH_TARGETS>& reachTargets();
	// The use key: the first kind with a thing in reach, else a switch or a mover. False: none in reach.
	bool use();
	// Plan fort-steward: the quest whose tent the party can put up where it stands (campToRaise); its use: put up, the
	// map staged anew, then its giver speaks.
	[[nodiscard]] const QuestRow* campHere() const;
	void putUpCamp();
	// Plan fort-church: the quest whose building craftsmen can raise by the party (siteHere); its use: the work begun,
	// the map staged anew. The buildings that stand by now: their quests met, their craftsmen home; what to say of it.
	[[nodiscard]] const QuestRow* buildingSite() const;
	void beginBuilding();
	std::vector<std::string> finishBuildings();
	// A follower with a quest for this map speaks up (followerQuest), once nothing chases the party and no screen is
	// open; so does the one whose tent was just put up.
	void followersSpeak();
	// What the use key would take where the party stands and looks, the movers aside (plan scenario-goto).
	[[nodiscard]] Scenario::GoTaken useTakes() const;
	[[nodiscard]] std::optional<BountyPlace> bountyPlace(Rng& rng) const; // plan monthly-bounties
	void pickPlant(int spot); // plan foraging: into the selected one's grid, or the next one's with room
	[[nodiscard]] FortDesk fortDesk(); // plan fort-buildings: the plots here, if this is the fort's land
	void plotChanged(const std::string& plot); // an order, a pulling down: it stands so once the talk is over
	void openChest(int chest); // plans dungeon-chests, chest-screen: its screen, or why there is none
	void disarm(int trap); // plan traps-secret-doors
	std::string spring(int trap); // it goes off, said on the message line
	void updateTraps();
	[[nodiscard]] ChestState::Sees sight() const; // what the party's eye sees past the walls
	[[nodiscard]] int plantAt(const ViewRay& ray) const; // the unpicked plant under a ray; -1 none
	[[nodiscard]] std::string lookAt(const ViewRay& ray) const;
	// The plant, the door along the ray that wins over what stands `nearest` metres along it.
	[[nodiscard]] std::optional<ReachLook> lookAtPlant(const ViewRay& ray, float nearest) const;
	[[nodiscard]] std::optional<ReachLook> lookAtDoor(const ViewRay& ray, float nearest) const;
	float turnSeconds(float seconds); // plan turn-mode
	bool turnAllowsAction();
	[[nodiscard]] std::string turnBanner() const;
	void moveParty(const bool* keys, float seconds);
	void landHard(const HardLanding& landing);
	[[nodiscard]] const std::vector<Look>& looksHere() const;
	// A click on the view (plan monster-combat): a monster under it attacked, a corpse looted, else the use key's;
	// nothing in reach: a free shot (plan free-shot).
	void clickView(float mx, float my);
	void clickMonster(int monster); // a living one
	void shootFree(const ViewRay& ray); // plan free-shot
	[[nodiscard]] ViewRay rayAt(float mx, float my) const; // through a window pixel
	// The right button pressed on the view (plan monster-info): the monster or the villager under it shows its info
	// box until the button is let go; true when one is there.
	bool holdMonsterInfo(float mx, float my);
	void drawMonsterInfo(int w, int h);
	void attackKey(); // Q
	// Magic (plan magic-normal-spells): a spell picked in the spellbook is cast at once (party, none), or aimed: at a
	// monster (a click on one, Q the closest) or at a portrait (a click, 1 to 4); Escape drops the aim.
	void pickSpell(const SpellRow& spell);
	void readScroll(int member, const ItemRow& scroll); // plan spell-scrolls: cast or aimed as a picked spell
	// Cast at once, or aimed where the spell at `rank` needs a target.
	void startSpell(int member, const SpellRow& spell, Rank rank, const ItemRow* scroll);
	// Way Home (plan magic-master): which town, then the cast and the trip.
	void askHome(int member, const SpellRow& spell, const ItemRow* scroll);
	bool castSpell(
		int member,
		const SpellRow& spell,
		int monster,
		int character,
		const ItemRow* scroll = nullptr,
		int mark = -1
	);
	void quickSpell(); // Z: the next ready one's quick spell, as Q attacks
	void aimAt(int monster, int character, int mark = -1); // the aimed spell cast
	// A key's action (plan exploration-split: the table in key_actions.h); actMore: the rest of them.
	void act(Action action);
	void actMore(Action action, bool exploring);
	void mouse(const SDL_Event& event); // the clicks and free look's turn
	void leftClick(const SDL_Event& event);
	void rightClick(const SDL_Event& event);
	[[nodiscard]] int hirelingAt(float x, float y) const; // the hired help's or a follower's portrait there; -1: none
	[[nodiscard]] const NpcRow* followerAt(int slot) const; // that portrait's person if a follower; null: hired, nobody
	void toggleFreeLook();
	// Plan save-load: the main menu opened; a save into a slot (false: not written, the message line says so); a save
	// file loaded (false: `error` says why); F9; the menu's Load or Save taken.
	void openMenu();
	bool saveInto(int slot, const std::string& name);
	bool loadFrom(const std::string& path, std::string& error);
	void quickLoad();
	void takeMenuRequest();
	// The trip taken (plan map-links): false when the window closed during its loading.
	bool takeTrip(const Trip& trip);
	void enterWorld();
	bool restage(); // plan map-stages: the same
	// The frame's systems in turn (plan exploration-split); the GL-free rules in src/rules/world_update.h.
	void updateWorld(float seconds, int now);
	void updateObstacles();
	void updateMarks(); // plan fire-proving-grounds
	void runWorld(float world); // the world's seconds: the clock, the monsters, the villagers
	void updateSoundscape(float seconds);
	void fallAndWake(float seconds);
	void washAshore(float seconds); // Water Walk (plan water-walk)
	static void say(const std::vector<std::string>& messages); // on the message line
	[[nodiscard]] const std::vector<Obstacle>& obstaclesHere() const; // the map's decor
	void updateMovers(float seconds);
	void watchEdges();
	void updateHints();
	void hidePicked();
	void turnHated(); // plan reputation: its people attack a party their faction hates
	[[nodiscard]] std::vector<SceneLight> ownLights(const Daylight& day) const; // plan magic-normal-spells
	// The frame drawn (plan exploration-split): the view, the glare, the minimap, the party bar's frame.
	float drawView(int w, int h, const Daylight& day, const Clouds& clouds);
	void easeGlare(float glare);
	void followMinimap();
	[[nodiscard]] PartyHudFrame hudFrame(const Float3& sunColour, const ScreenContext& shown) const;

	Parts p_;
	ActionSounds actions_; // plan action-sounds; before the screens that play it
	CharacterScreen character_;
	// A spell waiting for its target (plan magic-normal-spells): a monster's click or a portrait's.
	struct Aim {
		const SpellRow* spell = nullptr;
		int caster = -1;
		const ItemRow* scroll = nullptr; // cast from it (plan spell-scrolls)
	};
	std::optional<Aim> aim_;
	SpellbookScreen spellbook_;
	ChestScreen chest_; // plan chest-screen
	StorageScreen storage_; // plan fort-buildings
	MapScreen map_; // plans map-screen, cartography
	MainMenuScreen menu_; // plan main-menu: over the paused game
	ScreenStack screens_;
	ScreenContext context_; // this frame's, for the events
	bool timePassed_ = false; // out of the party's sight, not looked at yet (restage)
	const QuestRow* raised_ = nullptr; // the tent put up just now: its giver has to speak yet (plan fort-steward)
	std::optional<Trip> trip_; // a door's or the travel prompt's, taken before the next move (plan map-links)
	EdgeWatch edgeWatch_;
	const SacredForest* sacredNear_ = nullptr; // the one the party is in (plan reputation): its name shows on entering
	NearThings near_; // what was in reach last frame, by kind: a hint shows once as its thing comes in reach
	float washFade_ = 0.f; // 1 to 0: the view black, then clear, after the water washed the party ashore
	int turnActor_ = -1; // the character whose turn waits, this frame
	bool roundSeen_ = false; // this round's attack phase began (every character made ready)
	std::string look_; // the right button held on a door, plant or decor: its info box's text (plan classic-mouse-mode)
	// The monster (or the walker) whose info box shows while the right button is held (plan monster-info); -1: none.
	int infoMonster_ = -1, infoWalker_ = -1;
	MonsterInfoView infoView_;
	bool pointerHeld_ = false; // the window holds the pointer (relative mouse mode) for free look
	bool enemiesNear_ = false; // a rest refused (plan calendar): set each frame
	int last_ = 0; // the last update's GameClock time
	int now_ = 0;
	float glare_ = 0.f; // the glare shown, eased towards the frame's (plan weather-sunlight)
	SunOpen sunOpen_; // the share of the sun in the open; late but in a scenario run and --shot (plan sun-glare-stall)
	int glareAt_ = 0; // the GameClock time it was last eased at
	AnimalSounds animals_; // plan animal-sounds
	Soundscape soundscape_; // the music, the ambience layers (the rain's loop: plan rain), placed one-shots
	std::unique_ptr<GameState> loaded_; // load's
	// Plan save-load: the play time at the last save or load (unsaved progress after it), the view's picture for the
	// next save, grabbed from the next frame drawn (the menu opened, F5), a quick save waiting for it.
	double savedPlay_ = 0.0;
	SavePicture picture_;
	std::string viewMap_; // the map the 3D view was last asked for, and how often it was drawn there (plan
	int viewsHere_ = 0; // scenario-skip-view)
	bool grabPicture_ = false;
	bool quickSave_ = false;
};

#endif
