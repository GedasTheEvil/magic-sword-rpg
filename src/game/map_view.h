#ifndef MAP_VIEW_H
#define MAP_VIEW_H

// The map screen (plans map-screen, cartography; rules and layout: src/rules/map_screen.h): M opens it on the area page
// for a party that reads maps (else the message line refuses), M or Escape closes it, its button turns to the world
// page and back. A full screen that holds the world still. The area page: the map the party is on over the whole
// square, its seen cells in the minimap's tones on parchment, the unseen ones blank parchment; the doors and region
// exits seen, the party's arrow. The world page: the regions visited, each its picture, its name and the party's mark.

#include "screen.h"
#include "world_scene.h"
#include "../render/font.h"
#include "../rules/game_state.h"
#include "../rules/map_screen.h"
#include "../world/tables.h"
#include <memory>
#include <vector>

class MapScreen : public Screen {
  public:
	MapScreen(const Tables& tables, GameState& game, const std::unique_ptr<World>& world);
	// M: the area page opens, or the message line refuses.
	void open();
	[[nodiscard]] bool isOpen() const override { return open_; }
	void close() override { open_ = false; }
	[[nodiscard]] const char* name() const override { return page_ == MapPage::Area ? "map" : "worldmap"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }

  private:
	void drawArea(const MapScreenLayout& l);
	void drawWorld(const MapScreenLayout& l);

	const Tables& tables_;
	GameState& game_;
	const std::unique_ptr<World>& world_;
	bool open_ = false;
	MapPage page_ = MapPage::Area;
	// The area page, made as it opens: the map's tones over its grid's square, its doors (plan points).
	std::vector<MapTone> tones_;
	std::vector<PlanPoint> doors_;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
};

#endif
