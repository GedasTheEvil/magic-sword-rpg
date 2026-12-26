#ifndef FPS_OVERLAY_H
#define FPS_OVERLAY_H

// The FPS overlay (plan perf-tools): the frames a second and their times in the view's top right corner, at its second
// level the time of each pass too (the costliest one red). F3 steps through the levels, Options' "Show FPS" (kept in
// settings.ini) and --fps put it on; the texts and the layout: core/perf_stats.h, the measuring: render/frame_timer.h.

#include "../core/perf_stats.h"

namespace FpsOverlay {
// Options' "Show FPS" in force: off, or on at the level it has (the first one when it was off).
void show(bool on);
// F3: the next level; true while it shows (the setting follows it).
bool step();
// Once a frame, over everything; nothing while off. `brief`: the first level's lines alone (over the main menu, whose
// rows the passes would cover); `left`: in the left corner (over a building's screen).
void draw(int resX, int resY, bool brief = false, bool left = false);
// Its fonts, before the GL context goes.
void release();
} // namespace FpsOverlay

#endif
