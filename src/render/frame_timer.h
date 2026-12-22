#ifndef FRAME_TIMER_H
#define FRAME_TIMER_H

// Where a frame's time goes (plan perf-tools; docs/development.md, Performance): the CPU's clock and GL_TIME_ELAPSED
// queries per pass (core/perf_stats.h), the draw calls and triangles. The queries are read a few frames late, when
// the GPU has them ready: measuring never waits for it. Off (the start), a Scope or drew() is one test of a bool, no
// GL call.
//
// Scopes nest: the inner one's time is its own, not the outer's (GL runs one such query at a time), so a frame's
// passes add up to the frame. GlWindow::swap ends a frame.

#include "../core/perf_stats.h"
#include <vector>

namespace FrameTimer {

enum class Mode : std::uint8_t { Off, Frames, Passes }; // Frames: the frames' lengths alone

// Taken over at the next swap outside any Scope.
void setMode(Mode mode);

// GlWindow::swap's, round the swap.
void beforeSwap();
void afterSwap();

// The frames finished since the last call, the oldest first, added to `out`. `wait`: also those the GPU has not
// finished (the end of a benchmark).
void take(std::vector<Perf::FrameSample>& out, bool wait = false);
// The queries deleted, before the GL context goes.
void release();

namespace detail {
extern bool gPasses; // Mode::Passes in force
void enter(Perf::Pass pass);
void leave();
void count(int vertices);
} // namespace detail

// The time from here to the block's end is `pass`'s.
class Scope {
  public:
	explicit Scope(Perf::Pass pass) : on_(detail::gPasses) {
		if (on_)
			detail::enter(pass);
	}
	~Scope() {
		if (on_)
			detail::leave();
	}
	Scope(const Scope&) = delete;
	Scope& operator=(const Scope&) = delete;

  private:
	bool on_;
};

// After each glDraw*: a draw call of `vertices` vertices (three a triangle).
inline void drew(int vertices) {
	if (detail::gPasses)
		detail::count(vertices);
}

} // namespace FrameTimer

#endif
