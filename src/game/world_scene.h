#ifndef WORLD_SCENE_H
#define WORLD_SCENE_H

// The map the party is on, as the game shows it (plan architecture-game-state, step 1: out of main.cpp): an outdoor
// region or an indoor map with its ground and views, its placed models and flames, the lights and the 3D frame, the
// party's start on it, its doors and the trip to another map (plan map-links).

#include "indoor_view.h"
#include "link_screens.h"
#include "loading_view.h"
#include "options.h"
#include "party_hud.h"
#include "terrain_view.h"
#include "../render/animated_model.h"
#include "../render/fire.h"
#include "../render/lighting.h"
#include "../render/sun_open.h"
#include "../render/textures.h"
#include "../rules/character.h"
#include "../rules/chests.h"
#include "../rules/forage.h"
#include "../rules/fruit_trees.h"
#include "../rules/traps.h"
#include "../rules/game_state.h"
#include "../world/collision.h"
#include "../world/daylight.h"
#include "../world/decor_row.h"
#include "../world/weather.h"
#include "../world/flames.h"
#include "../world/indoor.h"
#include "../world/links.h"
#include "../world/map_stages.h"
#include "../world/map_state.h"
#include "../world/movement.h"
#include "../world/movers.h"
#include "../world/region.h"
#include "../world/spell_marks.h"
#include "../world/tables_fwd.h"
#include "fight.h"
#include "villagers.h"
#include "../world/monster_row.h"
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

class GlWindow;

constexpr double Z_FAR = 1000.0;

// A model file with one texture, loaded once and drawn wherever it stands.
struct Shared {
	std::unique_ptr<AnimatedModel> model;
	Texture texture;
	std::unique_ptr<Texture> relief; // its normal map, null without one (plan building-normal-maps)
	std::unique_ptr<DetailMap>
		detail; // its tiling detail from close by, null without one (plan building-detail-textures)
	std::unique_ptr<Texture> edge; // its fieldstones' distance to their joints
	float reach = 0.f; // metres from its middle to its farthest corner along the ground, at scale 1
	float height = 0.f; // metres from its origin to its top, at scale 1
};

constexpr size_t NO_PLANT = SIZE_MAX;

// One placed model or monster: which one, where, its own animation playback.
struct Standing {
	Shared* shared = nullptr;
	float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f;
	float scale = 1.f; // a monster's size (its model is unit size); a decor model is in metres
	AnimPlayback playback{};
	WindowLight windows = WindowLight::Dark; // its panes lit at night (plan night-lights)
	std::uint32_t seed = 0; // houseSeed
	bool hidden = false; // not drawn: a forage plant picked (plan foraging)
};

// A placed decor's box and its name (plan classic-mouse-mode): a right-click on it shows the name.
struct Look {
	Obstacle box;
	std::string name;
};

// What every map has (plan map-common): its directory's name, its header (an indoor map's inherited, indoor.h) and
// its decor's boxes.
struct MapCommon {
	std::string name; // its directory in content/maps/<group>/ (mapName)
	MapHeader header;
	std::vector<Obstacle> obstacles; // the boxes of its decor (plan object-collision)
	std::vector<Look> looks; // its decor's, blocking or not (plan classic-mouse-mode)
};

// The map --map loaded, with its drawn ground (null until the GL context is up).
struct Outdoors {
	MapCommon common;
	Region region;
	std::unique_ptr<TerrainView> view;
	std::unique_ptr<OutdoorGround> ground; // over region: made once the world stands where it stays
	std::string staged; // what stands on it (plan map-stages, stageMark)
	std::vector<Obstacle> withMonsters; // its obstacles and its living monsters' this frame (plan monster-combat): the
										// party's
};
struct Indoors {
	MapCommon common;
	IndoorMap map;
	std::unique_ptr<IndoorView> view;
	std::unique_ptr<IndoorGround> ground;
	std::unique_ptr<MapMovers> movers; // its doors and lifts (plan map-movers), moving map's sectors
	std::unique_ptr<SpellMarks> marks; // plan fire-proving-grounds
};
using World = std::variant<Outdoors, Indoors>;

// The parts both kinds have, without a branch on the kind (plan map-common).
[[nodiscard]] const MapCommon& common(const World& world);
[[nodiscard]] MapCommon& common(World& world);
[[nodiscard]] const Ground& groundOf(const World& world);
[[nodiscard]] const std::vector<PlacedDecor>& decorOf(const World& world);

// What shows of a world (with the GL context): its views, its placed models and flames, the minimap's dots.
struct Scene {
	std::vector<Standing> standing;
	std::vector<Flame> flames;
	MinimapView minimap;
	std::vector<DoorSpot> doors; // where its doors are used (plan map-links)
	std::vector<size_t> fruit; // a fruit tree's fruit in `standing`, by the tree's number; NO_PLANT: did not load
	std::vector<size_t> plants; // a forage spot's plant in `standing` (NO_PLANT: its model did not load), by the spot's
								// number (plan foraging)
	// A spell mark (plan fire-proving-grounds), by its number: its decor unstruck and struck in `standing` (NO_PLANT:
	// none) and their flames; ShowMarks shows the one that is.
	struct ShownMark {
		size_t before = NO_PLANT, after = NO_PLANT;
		std::optional<Flame> beforeFlame, afterFlame;
	};
	std::vector<ShownMark> marks;
	// A chest (plan dungeon-chests), by its number: its two models in `standing` (NO_PLANT: did not load).
	struct ShownChest {
		size_t shut = NO_PLANT, open = NO_PLANT;
	};
	std::vector<ShownChest> chests;
	// What shows of a trap or a secret door once it is seen (plan traps-secret-doors), by its number in
	// TrapState::all(): its model in `standing`; NO_PLANT: a chest's, or it did not load.
	std::vector<size_t> traps;
	size_t stillFlames = 0, stillObstacles = 0, stillLooks = 0; // the map's own, before the marks'
};

// The 3D frame: the sky or the map's lights, the shadows, the map, its models, monsters, villagers, water and flames.
// A light of the party's own (plan magic-normal-spells): Torchlight's round the party, a spell's missile's.
struct SceneLight {
	float x = 0.f, y = 0.f, z = 0.f;
	Lighting::LightDef def{};
	std::uint32_t seed = 0;
};
// The models', the monsters' and the villagers' clips a frame on: part of DrawScene, alone for a frame that is not
// drawn (plan scenario-skip-view), so that the next one drawn looks the same.
void PoseScene(std::vector<Standing>& standing, Fight& fight, Villagers& villagers);
// `lights`: the party's own, added first (the first is the one the nearest lights gather round).
void DrawScene(
	World& world,
	const Camera& cam,
	std::vector<Standing>& standing,
	const std::vector<Flame>& flames,
	Fight& fight,
	Villagers& villagers,
	const Daylight& day,
	const Clouds& clouds,
	const std::vector<SceneLight>& lights,
	int width,
	int height
);
// The window's pixels round the sun, for SunOpen::share, right after DrawScene (its matrices); none off the screen.
std::optional<SunOpen::Rect> SunRect(const Camera& cam, const Float3& sunAt, int width, int height);
// The ray from the eye through the view's point (ndcX, ndcY), each -1 to 1 (plan monster-combat: a click on a monster).
ViewRay RayThrough(const Camera& cam, float ndcX, float ndcY, float aspect);

// Where the party starts outdoors: --at and --yaw, else the region's start line, else its middle; on the ground (in
// deep water too: it walks out).
Camera StartOutdoors(const Outdoors& outdoors, const Options& o);
// Indoors: --at on the highest floor there, else the entrance (--entrance or the first) on the floor under it. None
// (with the error printed) for an unknown entrance or a point in no sector.
std::optional<Camera> StartIndoors(const Indoors& indoors, const Options& o);
// Loads the map in `dir`: an indoor map or a region, with its ground (made where the world stays: it holds the map by
// reference), its movers where its state in `maps` left them (plan game-state-complete; none: at FROM), a region's
// plots and quests' lines as they stand at `time` (plan map-stages). Null, with the errors, on any.
std::unique_ptr<World> LoadWorld(
	const Tables& tables,
	const std::string& dir,
	std::vector<std::string>& errors,
	const MapStates* maps = nullptr,
	const StageTime& time = {}
);
// The day and the quests done a map is staged by (plan map-stages), `days` from now. It reads `party` when asked: it
// must outlive it.
StageTime stageTimeOf(const Party& party, GameTime time, int days = 0);
// Whether something else would stand on the map were it loaded now (plan map-stages).
bool StagesStale(const World& world, const MapStates& maps, const StageTime& time);
// The map loaded and shown anew where the party stands (plan map-stages), moved off what now stands there. False, with
// the errors: the world stays as it was.
bool Restage(
	const GlWindow& window,
	bool& quit,
	const Tables& tables,
	const MapStates& maps,
	const StageTime& time,
	const std::string& mapDir,
	std::unique_ptr<World>& world,
	Scene& scene,
	Camera& cam,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
);
// The map's forage spots on its ground (plan foraging: forageSpots with their heights; none indoors) and its lying
// items (plan promotion-quests: lyingSpots).
std::vector<ForageSpot> ForageSpotsOf(const World& world, const Tables& tables);
// The map's fruit trees on its ground (plan map-items); none indoors.
std::vector<FruitTree> FruitTreesOf(const World& world, const Tables& tables);
// Each tree's fruit drawn while it has some on the clock's day.
void ShowFruit(const FruitTreeState& trees, int gameDay, Scene& scene);
// The map's chests, each on its floor (plan dungeon-chests).
std::vector<PlacedChest> ChestsOf(const World& world);
// Each chest shown shut or open, as `chests` has it.
void ShowChests(const ChestState& chests, Scene& scene);
// The traps and secret doors on it, as the party's `state` of the map has them (plan traps-secret-doors).
TrapState TrapsOf(const World& world, const Tables& tables, const MapState& state);
// The plates seen shown, the cracks round the secret doors seen and still shut.
void ShowTraps(const TrapState& traps, Scene& scene);
// The steps ShowWorld reports to the loading screen (plan loading-screen): its view, then each placed decor.
int ShowWorldSteps(const World& world);
// `loading` (plan loading-screen, may be null) steps once per ShowWorldSteps.
Scene ShowWorld(
	World& world,
	const Tables& tables,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors,
	LoadingScreen* loading
);
// The spell marks as they stand now (plan fire-proving-grounds): their models, flames, boxes and names.
void ShowMarks(World& world, const Tables& tables, Scene& scene);
// The door in reach used (plan map-links): its building's screen opens, or the trip to its map comes back.
std::optional<Trip>
UseDoor(const World& world, const Scene& scene, const Camera& cam, const std::string& mapDir, LinkScreens& screens);
// The use key where no door to a map or building is in reach (plan map-movers): a switch or a mover, the locked one's
// message. False: none in reach.
bool UseMover(Indoors& indoors, const Tables& tables, const Party& party, const Camera& cam);
// Where a door leads (plan classic-mouse-mode: its info box).
struct DoorWay {
	std::string to; // the building's name (buildingName), the map's
	bool exit = false; // an indoor map's way out
};
DoorWay DoorWayOf(const World& world, const Tables& tables, int door);
// What a door in reach says on the message line.
std::string DoorHint(const World& world, const Tables& tables, int door);
// The trip taken (plan map-links): its map loaded beside `mapDir` and shown (its movers as `maps` says), the party at
// its arrival on the walkable ground nearest it. False, with the errors, when the map does not load or has no such
// arrival: the party stays.
bool TakeTrip(
	const GlWindow& window,
	bool& quit,
	const Trip& trip,
	const Tables& tables,
	const MapStates& maps,
	const StageTime& time,
	std::string& mapDir,
	std::unique_ptr<World>& world,
	Scene& scene,
	Camera& cam,
	std::map<std::string, std::unique_ptr<Shared>>& models,
	std::vector<std::string>& errors
);

#endif
