#include "rest_screen.h"

#include "party_hud.h" // drawSky
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include "../rules/knowledge.h"
#include "../world/calendar.h"
#include <algorithm>
#include <format>
#include <string>

namespace {

using ui::Rect;

bool knowsCalendar(const RestContext& c) { return c.party != nullptr && knows(*c.party, "calendar"); }

// The text field's lines: the date, the time, the season, the food; what runs.
std::vector<std::string> lines(const RestContext& c, bool running, RestButton run) {
	const GameTime& t = *c.time;
	const Date date = dateOf(t.day());
	const int doy = dayOfYear(date);
	const char* part = dayPartName(dayPart(doy, t.minuteOfDay()));
	std::vector<std::string> out;
	if (knowsCalendar(c)) {
		out.push_back(exactDate(*c.months, date));
		out.push_back(std::format("{}, {}", t.clockText(), part));
	} else {
		out.push_back(roughDate(*c.months, date));
		out.emplace_back(part);
		out.back()[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(out.back()[0])));
	}
	out.emplace_back(seasonName(seasonOf(date.month)));
	out.push_back(std::format("Food: {} (a rest eats {})", c.party->food, restFood(*c.party)));
	if (running)
		out.emplace_back(run == RestButton::Rest ? "The party sleeps..." : "The party waits...");
	return out;
}

} // namespace

std::vector<RestButton> RestScreen::buttons(const RestContext& c) { return restButtons(knowsCalendar(c)); }

void RestScreen::choose(RestButton button, RestContext& c) {
	if (running())
		return;
	if (button == RestButton::Leave) {
		open_ = false;
		return;
	}
	const RestCheck check = button == RestButton::Rest ? canRest(*c.party, c.enemiesNear) : canWait(c.enemiesNear);
	if (check != RestCheck::Ok) {
		ui::message(restRefusal(check));
		return;
	}
	run_ = button;
	switch (button) {
	case RestButton::Rest:
		eatForRest(*c.party);
		left_ = REST_MINUTES;
		break;
	case RestButton::WaitHour:
		left_ = WAIT_MINUTES;
		break;
	case RestButton::WaitDawn:
		left_ = nextDawn(c.time->minutes) - c.time->minutes;
		break;
	case RestButton::Leave:
		break;
	}
}

void RestScreen::pass(double minutes, RestContext& c) {
	if (!running())
		return;
	const double step = std::min(minutes, left_);
	c.time->minutes += step;
	left_ -= step;
	if (left_ > 1e-6)
		return;
	left_ = 0.0;
	switch (run_) {
	case RestButton::Rest:
		rested(*c.party);
		ui::message("The party wakes rested");
		break;
	case RestButton::WaitHour:
		ui::message("An hour passes");
		break;
	case RestButton::WaitDawn:
		ui::message("Dawn breaks");
		break;
	case RestButton::Leave:
		break;
	}
}

void RestScreen::update(float seconds, RestContext& c) {
	pass(static_cast<double>(std::max(seconds, 0.f)) * RUN_MINUTES_PER_SECOND, c);
}

void RestScreen::handle(const SDL_Event& event, int windowW, int windowH, RestContext& c) {
	if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
		if (event.key.scancode == SDL_SCANCODE_ESCAPE || event.key.scancode == SDL_SCANCODE_R) {
			pass(left_, c); // a run ends at once
			open_ = false;
		}
		return;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT) {
		ui::holdInfo();
		return;
	}
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT) {
		ui::releaseInfo();
		return;
	}
	if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN || event.button.button != SDL_BUTTON_LEFT)
		return;
	ui::releaseInfo();
	const std::vector<RestButton> shown = buttons(c);
	const ui::RestLayout l = ui::restLayout(static_cast<int>(shown.size()));
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
	float x = 0.f, y = 0.f;
	ui::toCanvas(area, windowW, windowH, static_cast<int>(event.button.x), static_cast<int>(event.button.y), x, y);
	for (size_t i = 0; i < l.options.size(); i++)
		if (l.options[i].contains(x, y))
			choose(shown[i], c);
}

void RestScreen::draw(
	int resX,
	int resY,
	std::optional<ui::Point> mouse,
	int windowW,
	int windowH,
	const RestContext& c
) {
	if (!open_)
		return;
	ui::ensureScreenFonts(title_, heading_, body_, small_, 8.f, fontGeneration_);
	glDisable(GL_DEPTH_TEST);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	float mx = -1.f, my = -1.f;
	if (mouse) {
		const Rect pointArea = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, windowW, windowH);
		ui::toCanvas(pointArea, windowW, windowH, static_cast<int>(mouse->x), static_cast<int>(mouse->y), mx, my);
	}
	const std::vector<RestButton> shown = buttons(c);
	const ui::RestLayout l = ui::restLayout(static_cast<int>(shown.size()));
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::panel(l.page, 1.f);
	ui::ornamentBand(l.band);
	const char* title = "Rest";
	const float titleW = title_.TextWidth(title) + 8.f;
	const Rect label = {l.title.cx() - titleW / 2, l.title.y, titleW, l.title.h};
	ui::field(label, 1.f);
	ui::strokeRect(label, ui::WOOD, 1.f, 1.5f);
	drawSky(l.sky, dayOfYear(c.time->day()), c.time->minuteOfDay());
	ui::field(l.text, 1.f);
	ui::strokeRect(l.text, ui::WOOD_LIGHT, 1.f, 1.f);
	std::vector<Rect> tiles;
	for (size_t i = 0; i < l.options.size(); i++) {
		const ui::TileStyle style = running()					   ? ui::TileStyle::Disabled
									: shown[i] == RestButton::Rest ? ui::TileStyle::Red
																   : ui::TileStyle::Linen;
		tiles.push_back(ui::tile(l.options[i], style, l.options[i].contains(mx, my), false));
	}
	ui::beginText();
	ui::textCenteredIn(title_, label, title, ui::palette().ink);
	float y = l.text.y + l.text.h - 6.5f;
	for (const std::string& line : lines(c, running(), run_)) {
		ui::textCentered(body_, l.text.cx(), y, line.c_str(), ui::palette().ink);
		y -= 5.f;
	}
	for (size_t i = 0; i < tiles.size(); i++) {
		const bool red = !running() && shown[i] == RestButton::Rest;
		ui::textCenteredIn(body_, tiles[i], restButtonName(shown[i]), red ? ui::ORNAMENT_WHITE : ui::palette().ink);
	}
	ui::beginShapes();
	if (l.sky.contains(mx, my))
		ui::info(l.sky, timeText(*c.months, *c.time, knowsCalendar(c)));
	ui::drawInfo(small_);
	ui::endScreen();
}
