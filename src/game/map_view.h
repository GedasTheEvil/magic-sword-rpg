#ifndef MAP_VIEW_H
#define MAP_VIEW_H

// The map screen (plans map-screen, cartography, world-map; rules and layout: src/rules/map_screen.h): M opens it, the
// area's page for a party that reads maps, else the world map; M closes it, Escape and the button go a page back. A
// full screen that holds the world still. The area's page: the map the party is on over the whole square, its seen
// cells in the minimap's tones on parchment, the unseen ones blank parchment; the doors and region exits seen, the
// party's arrow. The world's: a painted picture (media/textures/ui/world_map.png, tools/textures/world_map.py), no
// clicks on it.

#include "screen.h"
#include "world_scene.h"
#include "../render/font.h"
#include "../render/textures.h"
#include "../rules/game_state.h"
#include "../rules/map_screen.h"
#include "../world/tables_fwd.h"
#include "../world/monster_row.h"
#include <memory>
#include <vector>

class MapScreen : public Screen {
  public:
	MapScreen(const Tables& tables, GameState& game, const std::unique_ptr<World>& world);
	void open();
	[[nodiscard]] bool isOpen() const override { return pages_.page != MapPage::Closed; }
	void close() override { pages_.close(); }
	[[nodiscard]] const char* name() const override { return pages_.page == MapPage::World ? "world_map" : "map"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }

  private:
	void drawMap(const MapScreenLayout& l);
	void drawArea(ui::Point mouse);
	void drawWorld(ui::Point mouse);

	const Tables& tables_;
	GameState& game_;
	const std::unique_ptr<World>& world_;
	MapPages pages_;
	Texture picture_; // the world map, loaded at its first look
	bool pictureAsked_ = false;
	// Made as it opens: the map's tones over its grid's square, its doors (plan points).
	std::vector<MapTone> tones_;
	std::vector<PlanPoint> doors_;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
};

#endif
