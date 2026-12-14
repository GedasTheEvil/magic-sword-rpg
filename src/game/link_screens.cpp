#include "link_screens.h"

#include "../render/gl/gl_includes.h"
#include <format>

namespace {

using ui::Rect;

// The building's picture until it has its own (plan map-links: a stub): a house under the sky, drawn with the parts.
void housePicture(const Rect& r) {
	const ui::Color sky = {0.55f, 0.70f, 0.86f}, skyLow = {0.82f, 0.86f, 0.84f};
	const ui::Color grass = {0.36f, 0.50f, 0.22f}, grassLow = {0.26f, 0.38f, 0.16f};
	const ui::Color wall = {0.80f, 0.70f, 0.52f}, wallLow = {0.66f, 0.56f, 0.40f};
	const ui::Color roof = {0.45f, 0.20f, 0.14f};
	const float groundH = r.h * 0.3f;
	ui::fillRect({r.x, r.y + groundH, r.w, r.h - groundH}, sky, skyLow, 1.f);
	ui::fillRect({r.x, r.y, r.w, groundH}, grass, grassLow, 1.f);
	const Rect house = {r.cx() - r.w * 0.25f, r.y + groundH * 0.6f, r.w * 0.5f, r.h * 0.36f};
	ui::fillRect(house, wall, wallLow, 1.f);
	const float top = house.y + house.h;
	ui::triangle(
		house.x - r.w * 0.05f,
		top,
		house.x + house.w + r.w * 0.05f,
		top,
		house.cx(),
		top + r.h * 0.24f,
		roof,
		1.f
	);
	const Rect door = {house.cx() - house.w * 0.1f, house.y, house.w * 0.2f, house.h * 0.55f};
	ui::fillRect(door, ui::WOOD, ui::WOOD, 1.f);
	ui::fillRect(
		{house.x + house.w * 0.12f, house.y + house.h * 0.45f, house.w * 0.18f, house.h * 0.25f},
		ui::INK,
		ui::INK,
		0.8f
	);
	ui::fillRect(
		{house.x + house.w * 0.7f, house.y + house.h * 0.45f, house.w * 0.18f, house.h * 0.25f},
		ui::INK,
		ui::INK,
		0.8f
	);
	ui::strokeRect(r, ui::WOOD, 1.f, 1.5f);
}

} // namespace

void LinkScreens::openBuilding(const std::string& id) {
	kind_ = Kind::Building;
	title_ = displayName(id);
	text_ = "Nobody answers the door yet.";
	options_ = {"Leave"};
}

void LinkScreens::askTravel(const Trip& trip) {
	kind_ = Kind::Travel;
	trip_ = trip;
	title_ = "Travel";
	text_ =
		std::format("Travel to {}? It takes {} day{}.", displayName(trip.map), trip.days, trip.days == 1 ? "" : "s");
	options_ = {"Yes", "No"};
}

ui::DialogLayout LinkScreens::layout() const {
	return ui::dialogLayout(kind_ == Kind::Building, static_cast<int>(options_.size()));
}

std::optional<Trip> LinkScreens::choose(int option) {
	const Kind was = kind_;
	kind_ = Kind::None;
	if (was == Kind::Travel && option == 0)
		return trip_;
	return std::nullopt;
}

std::optional<Trip> LinkScreens::handle(const SDL_Event& event, int windowW, int windowH) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		switch (event.key.scancode) {
		case SDL_SCANCODE_ESCAPE:
		case SDL_SCANCODE_N:
			return choose(static_cast<int>(options_.size()) - 1); // Leave, No
		case SDL_SCANCODE_RETURN:
		case SDL_SCANCODE_KP_ENTER:
		case SDL_SCANCODE_SPACE:
		case SDL_SCANCODE_Y:
			return choose(0);
		default:
			return std::nullopt;
		}
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
		const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
		float x = 0.f, y = 0.f;
		ui::toCanvas(area, windowW, windowH, static_cast<int>(event.button.x), static_cast<int>(event.button.y), x, y);
		if (const int option = ui::dialogOptionAt(layout(), x, y); option >= 0)
			return choose(option);
	}
	return std::nullopt;
}

void LinkScreens::draw(int resX, int resY, std::optional<ui::Point> mouse, int windowW, int windowH) {
	if (!open())
		return;
	ui::ensureScreenFonts(titleFont_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	int hovered = -1;
	const ui::DialogLayout l = layout();
	if (mouse) {
		float x = 0.f, y = 0.f;
		const Rect pointArea = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
		ui::toCanvas(pointArea, windowW, windowH, static_cast<int>(mouse->x), static_cast<int>(mouse->y), x, y);
		hovered = ui::dialogOptionAt(l, x, y);
	}
	ui::beginCanvas(area);
	ui::beginShapes();
	if (kind_ == Kind::Travel) { // a box over the view; a building's page is on the full screen's ground (screenGround)
		ui::fillRect(area, ui::BLACK, ui::BLACK, 0.45f);
		ui::fillRect({l.page.x + 1.f, l.page.y - 1.2f, l.page.w, l.page.h}, ui::BLACK, ui::BLACK, 0.4f);
		ui::panel(l.page, 1.f);
	}
	ui::ornamentBand(l.band);
	if (l.picture.w > 0.f)
		housePicture(l.picture);
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	// The title on a field label of its own: dark text reads on any skin's panel.
	const float titleW = titleFont_.TextWidth(title_.c_str()) + 8.f;
	const Rect label = {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h};
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	std::vector<Rect> tiles;
	tiles.reserve(l.options.size());
	for (size_t i = 0; i < l.options.size(); i++)
		tiles.push_back(
			ui::tile(
				l.options[i],
				i == 0 ? ui::TileStyle::Red : ui::TileStyle::Linen,
				static_cast<int>(i) == hovered,
				false
			)
		);
	ui::beginText();
	ui::textCenteredIn(titleFont_, label, title_.c_str(), ui::palette().ink);
	const std::vector<std::string> lines = ui::wrap(body_, text_, l.text.w - 6.f);
	float y = l.text.y + l.text.h - 7.f;
	for (const std::string& line : lines) {
		ui::textCentered(body_, l.text.cx(), y, line.c_str(), ui::palette().ink);
		y -= 5.f;
	}
	for (size_t i = 0; i < tiles.size(); i++)
		ui::textCenteredIn(body_, tiles[i], options_[i].c_str(), i == 0 ? ui::ORNAMENT_WHITE : ui::palette().ink);
	ui::beginShapes();
	ui::endScreen();
}
