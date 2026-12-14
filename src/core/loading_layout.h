#ifndef LOADING_LAYOUT_H
#define LOADING_LAYOUT_H

// The loading screen's layout and progress (plan loading-screen), on the 160 x 100 canvas, GL-free: the screen
// (src/game/loading_view.h) draws it between the party creation and the world, and on a trip to another map.

#include "ui_layout.h"

namespace ui {

// Steps done of total as 0 to 1: 0 at the start (or with no steps), 1 at the end, never past it.
[[nodiscard]] float loadingFraction(int done, int total);

struct LoadingLayout {
	Rect title; // "Loading", centred on the canvas
	Rect name; // the map's name under it, centred
	Rect bar; // the progress bar's trough
};
[[nodiscard]] LoadingLayout loadingLayout();
// The part of the trough a `fraction` (0 to 1) fills, from its left end.
[[nodiscard]] Rect loadingFill(const LoadingLayout& layout, float fraction);

} // namespace ui

#endif
