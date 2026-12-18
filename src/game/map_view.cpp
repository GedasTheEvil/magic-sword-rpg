#include "map_view.h"
#include "party_hud.h" // toneColour, drawPartyArrow
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../world/links.h"
#include <SDL3/SDL_keyboard.h>
#include <array>
#include <string>
#include <variant>

namespace {

using ui::Color;
using ui::Rect;

constexpr Color PARCHMENT = {0.86f, 0.79f, 0.62f}; // the map's blank: unseen ground
constexpr float TONE_FADE = 0.2f; // a seen cell: its tone towards the parchment by this, a painted look
constexpr Color DOOR_MARK = {0.30f, 0.16f, 0.08f};

// Seen: its tone; no ground there (indoors a wall's or the rock's place) stays blank.
Color seenColour(MapTone tone) {
	return tone == MapTone::None ? PARCHMENT : ui::mix(toneColour(tone), PARCHMENT, TONE_FADE);
}

// A map picture over r: its tones, the unseen cells blank (`seen` null: all seen).
void mapPicture(const Rect& r, int cells, const std::vector<MapTone>& tones, const ExploredGrid* seen) {
	ui::fillRect(r, PARCHMENT, PARCHMENT, 1.f);
	if (cells > 0 && tones.size() == static_cast<size_t>(cells) * static_cast<size_t>(cells)) {
		std::vector<Color> colours;
		colours.reserve(tones.size());
		for (int row = 0; row < cells; row++)
			for (int col = 0; col < cells; col++) {
				const MapTone tone = tones[colours.size()];
				colours.push_back(seen == nullptr || seen->seenAt(col, row) ? seenColour(tone) : PARCHMENT);
			}
		ui::cellGrid(r, cells, cells, colours, 1.f);
	}
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

} // namespace

MapScreen::MapScreen(const Tables& tables, GameState& game, const std::unique_ptr<World>& world)
	: tables_(tables), game_(game), world_(world) {}

void MapScreen::open() {
	if (!readsMaps(game_.party)) {
		ui::message(MAP_REFUSAL);
		return;
	}
	open_ = true;
	page_ = MapPage::Area;
	tones_.clear();
	doors_.clear();
	const ExploredGrid* grid = game_.maps.grid(mapName(game_.mapDir));
	if (grid == nullptr || world_ == nullptr)
		return;
	std::vector<DoorSpot> doors;
	if (const auto* out = std::get_if<Outdoors>(world_.get())) {
		tones_ = minimapTones(out->region, grid->area);
		doors = doorSpots(out->region);
	} else if (const auto* in = std::get_if<Indoors>(world_.get())) {
		tones_ = minimapTones(in->map, tables_, grid->area, game_.cam.body.feet);
		doors = doorSpots(in->map);
	}
	for (const DoorSpot& d : doors)
		doors_.push_back({(d.a.x + d.b.x) / 2.f, (d.a.z + d.b.z) / 2.f});
}

bool MapScreen::handle(const SDL_Event& event, ScreenContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
		(event.key.scancode == SDL_SCANCODE_ESCAPE || event.key.scancode == SDL_SCANCODE_M))
		close();
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
		const ui::Point p = c.screenPoint(event.button.x, event.button.y);
		switch (mapScreenAt(mapScreenLayout(), p.x, p.y)) {
		case MapHit::Page:
			page_ = page_ == MapPage::Area ? MapPage::World : MapPage::Area;
			break;
		case MapHit::Close:
			close();
			break;
		case MapHit::None:
			break;
		}
	}
	return true; // it takes every event while open
}

void MapScreen::drawArea(const MapScreenLayout& l) {
	const std::string map = mapName(game_.mapDir);
	const ExploredGrid* grid = game_.maps.grid(map);
	if (grid == nullptr) {
		mapPicture(l.map, 0, {}, nullptr);
		return;
	}
	mapPicture(l.map, grid->area.cells, tones_, grid);
	std::vector<ui::Point> doors;
	for (const PlanPoint& d : doors_)
		if (grid->seenAt(d.x, d.z)) {
			const CanvasPoint p = mapPoint(grid->area, l.map, d.x, d.z);
			doors.push_back({p.x, p.y});
		}
	ui::diamonds(doors, l.map.w * 0.012f, DOOR_MARK, 1.f);
	// The region's exits seen: a cell seen along an edge with a neighbour names it there.
	struct Exit {
		CanvasPoint at;
		std::string name;
	};
	std::vector<Exit> exits;
	if (const auto* out = std::get_if<Outdoors>(world_.get())) {
		const Region& r = out->region;
		const float cell = grid->area.metres / static_cast<float>(grid->area.cells), in = cell / 2.f;
		for (size_t side = 0; side < r.text.edges.size(); side++) {
			const std::string& next = r.text.edges[side].region;
			if (next.empty())
				continue;
			const auto s = static_cast<Side>(side);
			const bool across = s == Side::North || s == Side::South; // the edge runs west to east
			const float length = across ? r.sizeX() : r.sizeZ();
			const float fixed = s == Side::North   ? in
								: s == Side::South ? r.sizeZ() - in
								: s == Side::West  ? in
												   : r.sizeX() - in;
			bool seen = false;
			for (float t = in; t < length && !seen; t += cell)
				seen = across ? grid->seenAt(t, fixed) : grid->seenAt(fixed, t);
			if (seen)
				exits.push_back(
					{mapPoint(grid->area, l.map, across ? length / 2.f : fixed, across ? fixed : length / 2.f),
					 "to " + displayName(next)}
				);
		}
	}
	const Camera& cam = game_.cam;
	const CanvasPoint party = mapPoint(grid->area, l.map, cam.body.x, cam.body.z);
	drawPartyArrow(party.x, party.y, l.map.w * 0.03f, cam.yawDeg);
	ui::beginText();
	for (const Exit& e : exits) {
		const float w = small_.TextWidth(e.name.c_str());
		const float x = std::clamp(e.at.x, l.map.x + w / 2.f + 1.f, l.map.x + l.map.w - w / 2.f - 1.f);
		const float y = std::clamp(e.at.y, l.map.y + 2.f, l.map.y + l.map.h - 4.f);
		ui::textCentered(small_, x, y, e.name.c_str(), ui::INK);
	}
	ui::beginShapes();
}

void MapScreen::drawWorld(const MapScreenLayout& l) {
	const MapMemory& memory = game_.maps;
	ui::fillRect(l.map, PARCHMENT, PARCHMENT, 1.f);
	const std::vector<Rect> rects = worldRects(worldPlaces(memory.regions), l.map);
	for (size_t i = 0; i < rects.size(); i++)
		mapPicture(rects[i], WORLD_MAP_CELLS, memory.regions[i].tones, nullptr);
	ui::strokeRect(l.map, ui::WOOD, 1.f, 1.5f);
	if (const std::optional<CanvasPoint> mark = worldMark(memory, l.map))
		drawPartyArrow(mark->x, mark->y, l.map.w * 0.03f, memory.yawDeg);
	ui::beginText();
	for (size_t i = 0; i < rects.size(); i++) {
		const std::string name = displayName(memory.regions[i].map);
		ui::textCentered(body_, rects[i].cx(), rects[i].y + rects[i].h - 5.f, name.c_str(), ui::INK);
	}
	ui::beginShapes();
}

void MapScreen::draw(const ScreenContext& c) {
	if (!open_)
		return;
	ui::ensureScreenFonts(title_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	ui::beginCanvas(ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, c.resX, c.resY));
	ui::beginShapes();
	float mx = -1.f, my = -1.f;
	if (const std::optional<ui::Point> at = c.pointerAt()) {
		const ui::Point p = c.screenPoint(at->x, at->y);
		mx = p.x;
		my = p.y;
	}
	const MapScreenLayout l = mapScreenLayout();
	if (page_ == MapPage::Area)
		drawArea(l);
	else
		drawWorld(l);
	ui::field(l.title, 1.f);
	ui::strokeRect(l.title, ui::WOOD, 1.f, 1.5f);
	ui::ornamentBand(l.band);
	const Rect page = ui::tile(l.page, ui::TileStyle::Linen, l.page.contains(mx, my), false);
	const Rect close = ui::tile(l.close, ui::TileStyle::Red, l.close.contains(mx, my), false);
	ui::beginText();
	const std::string title = page_ == MapPage::Area ? displayName(mapName(game_.mapDir)) : std::string("World map");
	ui::textCenteredIn(title_, l.title, title.c_str(), ui::palette().ink);
	ui::textCenteredIn(body_, page, page_ == MapPage::Area ? "World map" : "Area map", ui::palette().ink);
	ui::textCenteredIn(body_, close, "Close", ui::ORNAMENT_WHITE);
	ui::endScreen();
}
