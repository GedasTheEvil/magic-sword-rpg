#ifndef REST_SCREEN_H
#define REST_SCREEN_H

// The rest screen (plan calendar, MM's): R or a click on the sundial opens it, a full screen that holds the world
// still. It tells the time in the party's mode (roughly; exactly with the knowledge calendar), the season and the food
// left, and draws the sundial's sky large. Rest (8 hours, rules/rest.h) for every party; Wait 1 hour and Wait until
// dawn with calendar. Refused with an enemy near or without the food (the message line says why). While it rests or
// waits the clock runs fast (the sundial turns); then the screen stays open. Its layout: ui::restLayout
// (dialog_layout.h).

#include "screen.h"
#include "../core/dialog_layout.h"
#include "../render/font.h"
#include "../render/ui_draw.h"
#include "../rules/character.h"
#include "../rules/rest.h"
#include "../world/game_time.h"
#include "../world/tables_fwd.h"
#include <SDL3/SDL_events.h>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

// What the screen reads and changes.
struct RestContext {
	Party* party = nullptr;
	GameTime* time = nullptr;
	const std::vector<MonthRow>* months = nullptr;
	const std::vector<WeekdayRow>* weekdays = nullptr; // plan weekdays
	bool enemiesNear = false; // FightState::enemyNear within SAFE_DISTANCE
	RestPlace place = RestPlace::Normal; // the loaded map's (restPlace): how much a rest eats
};

class RestScreen : public Screen {
  public:
	// Game minutes a real second while it rests or waits: 8 hours in 3 seconds.
	static constexpr double RUN_MINUTES_PER_SECOND = 160.0;

	void open() { open_ = true; }
	[[nodiscard]] bool isOpen() const override { return open_; }
	// Resting or waiting: the clock runs fast.
	[[nodiscard]] bool running() const { return run_.running(); }
	// Its buttons now (restButtons by the party's calendar).
	[[nodiscard]] static std::vector<RestButton> buttons(const RestContext& c);
	// A button taken: a rest or a wait starts (or the message line says why not); Leave closes.
	void choose(RestButton button, RestContext& c);
	// Escape and R close it (a run in progress ends at once, its time passed); a click takes a tile; the right button
	// holds the sundial's info box.
	void handle(const SDL_Event& event, int windowW, int windowH, RestContext& c);
	// The fast clock: a run's time passes, a rest's end heals the party.
	void update(float seconds, RestContext& c);
	// Over the full screen's ground in a resX x resY window; `mouse` (the hover) in window points of a windowW x
	// windowH window.
	void draw(int resX, int resY, std::optional<ui::Point> mouse, int windowW, int windowH, const RestContext& c);

	// As a Screen (src/game/screen.h), on the context `context` gives each time: it takes every event.
	void setContext(std::function<RestContext()> context) { context_ = std::move(context); }
	void close() override { open_ = false; }
	[[nodiscard]] const char* name() const override { return "rest"; }
	bool handle(const SDL_Event& event, ScreenContext& c) override;
	void update(float seconds) override;
	void draw(const ScreenContext& c) override;
	[[nodiscard]] bool needsPointer() const override { return true; }
	[[nodiscard]] bool ownsInfo() const override { return true; }

  private:
	std::function<RestContext()> context_;
	bool open_ = false;
	RestRun run_;
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;

	// The run's time passed, at most `minutes` of it; at its end the message line says so.
	void pass(double minutes, RestContext& c);
};

#endif
