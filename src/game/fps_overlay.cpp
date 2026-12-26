#include "fps_overlay.h"

#include "../render/font.h"
#include "../render/frame_timer.h"
#include "../render/gl/gl_includes.h"
#include "../render/ui_draw.h"
#include <chrono>
#include <memory>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;
constexpr std::chrono::milliseconds REFRESH{250}; // the numbers hold this long, to be read

struct Fonts {
	Font title, heading, body, small;
	int generation = -1;
};

struct Overlay {
	Perf::Level level = Perf::Level::Off;
	Perf::LastSecond last;
	Perf::OverlayText text;
	bool brief = false; // the text's
	Clock::time_point textAt;
	std::vector<Perf::FrameSample> fresh;
	std::unique_ptr<Fonts> fonts;
};
Overlay gOverlay;

void setLevel(Perf::Level level) {
	if (level == gOverlay.level)
		return;
	gOverlay.level = level;
	gOverlay.last.clear();
	gOverlay.textAt = {}; // a new text at once
	FrameTimer::setMode(
		level == Perf::Level::Off	? FrameTimer::Mode::Off
		: level == Perf::Level::Fps ? FrameTimer::Mode::Frames
									: FrameTimer::Mode::Passes
	);
}

void row(Font& font, const Perf::OverlayLayout& l, std::size_t i, const ui::Color& ink) {
	const auto& cells = gOverlay.text.rows[i];
	const float y = l.rows[i].cy();
	ui::textMiddle(font, l.columns[0], y, cells[0].c_str(), ink);
	for (std::size_t c = 1; c < cells.size(); c++)
		ui::textMiddle(font, l.columns[c] - font.TextWidth(cells[c].c_str()), y, cells[c].c_str(), ink);
}

} // namespace

void FpsOverlay::show(bool on) { setLevel(Perf::levelFor(on, gOverlay.level)); }

bool FpsOverlay::step() {
	setLevel(Perf::nextLevel(gOverlay.level));
	return gOverlay.level != Perf::Level::Off;
}

void FpsOverlay::draw(int resX, int resY, bool brief, bool left) {
	Overlay& o = gOverlay;
	if (o.level == Perf::Level::Off)
		return;
	const FrameTimer::Scope timed(Perf::Pass::Overlay);
	o.fresh.clear();
	FrameTimer::take(o.fresh);
	for (const Perf::FrameSample& f : o.fresh)
		o.last.add(f);
	if (o.last.frames().empty())
		return; // just put on: the first frame is not over
	if (const Clock::time_point now = Clock::now(); now - o.textAt >= REFRESH || brief != o.brief) {
		o.text = Perf::overlayText(o.last, brief ? Perf::Level::Fps : o.level);
		o.brief = brief;
		o.textAt = now;
	}
	if (!o.fonts)
		o.fonts = std::make_unique<Fonts>();
	Fonts& f = *o.fonts;
	ui::ensureScreenFonts(f.title, f.heading, f.body, f.small, 8.f, f.generation);
	glViewport(0, 0, resX, resY);
	glDisable(GL_DEPTH_TEST);
	const float canvasW = ui::beginSquareCanvas(ui::hudCanvasH(), resX, resY);
	const Perf::OverlayLayout l = Perf::overlayLayout(o.text, canvasW, ui::hudCanvasH(), left);
	const ui::Palette& inks = ui::palette();
	ui::beginShapes();
	ui::field(l.panel, 0.9f);
	ui::strokeRect(l.panel, inks.rim, 1.f, 1.5f);
	ui::beginText();
	ui::textMiddle(f.body, l.fps.x, l.fps.cy(), o.text.fps.c_str(), inks.ink);
	ui::textMiddle(f.small, l.frame.x, l.frame.cy(), o.text.frame.c_str(), inks.ink);
	for (std::size_t i = 0; i < o.text.rows.size(); i++)
		row(f.small, l, i, i == 0 ? inks.inkDim : static_cast<int>(i) == o.text.costliest ? inks.inkRed : inks.ink);
	ui::endScreen();
}

void FpsOverlay::release() { gOverlay.fonts.reset(); }
