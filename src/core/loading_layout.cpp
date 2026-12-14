#include "loading_layout.h"
#include <algorithm>

namespace ui {

float loadingFraction(int done, int total) {
	if (total <= 0)
		return 0.f;
	return std::clamp(static_cast<float>(done) / static_cast<float>(total), 0.f, 1.f);
}

bool loadingRedraw(uint64_t lastMs, uint64_t nowMs, int done, int total) {
	return done >= total || nowMs < lastMs || nowMs - lastMs >= LOADING_REDRAW_MS;
}

LoadingLayout loadingLayout() {
	constexpr float W = 80.f;
	constexpr float X = (CANVAS_W - W) / 2;
	return {{X, 32.f, W, 8.f}, {X, 42.f, W, 6.f}, {X, 54.f, W, 5.f}};
}

Rect loadingFill(const LoadingLayout& layout, float fraction) {
	const Rect inner = layout.bar.inset(0.6f);
	return {inner.x, inner.y, inner.w * std::clamp(fraction, 0.f, 1.f), inner.h};
}

} // namespace ui
