// The loading screen's progress and layout (plan loading-screen): the fraction from steps done, the bar inside the
// canvas, the texts centred, the fill inside the trough.
#include "../../external/doctest/doctest.h"
#include "../../src/core/loading_layout.h"

using ui::Rect;

TEST_CASE("loading fraction runs 0 to 1 and never past 1") {
	CHECK(ui::loadingFraction(0, 10) == 0.f);
	CHECK(ui::loadingFraction(5, 10) == doctest::Approx(0.5f));
	CHECK(ui::loadingFraction(10, 10) == 1.f);
	CHECK(ui::loadingFraction(14, 10) == 1.f); // more steps than counted
	CHECK(ui::loadingFraction(-3, 10) == 0.f);
	CHECK(ui::loadingFraction(0, 0) == 0.f); // nothing to load: no division
	CHECK(ui::loadingFraction(3, 0) == 0.f);
}

TEST_CASE("loading layout: bar inside the canvas, texts centred, fill inside the trough") {
	const Rect canvas = {0, 0, ui::CANVAS_W, ui::CANVAS_H};
	const ui::LoadingLayout l = ui::loadingLayout();
	CHECK(l.bar.within(canvas));
	CHECK(l.title.within(canvas));
	CHECK(l.name.within(canvas));
	CHECK(l.title.cx() == doctest::Approx(ui::CANVAS_W / 2));
	CHECK(l.name.cx() == doctest::Approx(ui::CANVAS_W / 2));
	CHECK(l.bar.cx() == doctest::Approx(ui::CANVAS_W / 2));
	CHECK_FALSE(l.title.overlaps(l.name));
	CHECK_FALSE(l.name.overlaps(l.bar)); // the bar under the name
	CHECK(l.bar.y > l.name.y);
	CHECK(ui::loadingFill(l, 0.f).w == 0.f);
	CHECK(ui::loadingFill(l, 1.f).within(l.bar));
	CHECK(ui::loadingFill(l, 2.f).w == ui::loadingFill(l, 1.f).w); // clamped
	CHECK(ui::loadingFill(l, 0.5f).w < ui::loadingFill(l, 1.f).w);
}

TEST_CASE("fast-loading: the loading screen redraws about every 33 ms and on the last step") {
	// Pagirys: 1388 steps in 300 ms (a step every 0.2 ms) draw at most ~10 times, the last one among them.
	constexpr int TOTAL = 1388;
	uint64_t last = 0;
	int draws = 0;
	for (int done = 1; done <= TOTAL; done++) {
		const uint64_t now = static_cast<uint64_t>(done) * 300 / TOTAL;
		if (ui::loadingRedraw(last, now, done, TOTAL)) {
			draws++;
			last = now;
		}
	}
	CHECK(draws <= 10);
	CHECK(draws >= 2);
	CHECK(last == 300); // the last step drew
	CHECK(ui::loadingRedraw(100, 100, 5, 5)); // the last step draws at once
	CHECK_FALSE(ui::loadingRedraw(100, 120, 4, 5));
	CHECK(ui::loadingRedraw(100, 133, 4, 5));
	CHECK(ui::loadingRedraw(100, 50, 4, 5)); // a clock that went back: draw rather than freeze
}
