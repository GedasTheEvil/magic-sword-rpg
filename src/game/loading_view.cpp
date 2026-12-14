#include "loading_view.h"
#include "../core/loading_layout.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>

using ui::Rect;

void LoadingView::draw(const std::string& name, float fraction, int resX, int resY) {
	ui::ensureScreenFonts(title_, heading_, body_, small_, 6.f, fontGeneration_);
	glViewport(0, 0, resX, resY);
	glDisable(GL_DEPTH_TEST);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	const Rect area = ui::visibleArea(ui::CANVAS_W, ui::CANVAS_H, resX, resY);
	ui::beginCanvas(area);
	ui::beginShapes();
	ui::fillRect(area, ui::BLACK, ui::BLACK, 1.f);
	ui::panel(area, 1.f);
	const ui::LoadingLayout layout = ui::loadingLayout();
	ui::fillRect(layout.bar, ui::BAR_EMPTY, ui::BAR_EMPTY, 1.f);
	const Rect fill = ui::loadingFill(layout, fraction);
	if (fill.w > 0.f)
		ui::fillRect(fill, ui::ORNAMENT_RED, ui::ORNAMENT_RED_DARK, 1.f);
	ui::strokeRect(layout.bar, ui::WOOD, 1.f, 2.f);
	ui::beginText();
	ui::textCenteredIn(title_, layout.title, "Loading", ui::palette().ink);
	ui::textCenteredIn(heading_, layout.name, name.c_str(), ui::palette().inkDim);
	ui::endScreen();
}

void LoadingScreen::draw() {
	int w = 0, h = 0;
	window_.pixelSize(w, h);
	view_.draw(name_, ui::loadingFraction(done_, total_), w, h);
	window_.swap();
	lastDrawMs_ = SDL_GetTicks();
}

void LoadingScreen::step() {
	done_++;
	SDL_Event event;
	while (SDL_PollEvent(&event))
		if (event.type == SDL_EVENT_QUIT)
			quit_ = true;
	if (!quit_ && ui::loadingRedraw(lastDrawMs_, SDL_GetTicks(), done_, total_)) // plan fast-loading
		draw();
}
