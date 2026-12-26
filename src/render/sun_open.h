#ifndef SUN_OPEN_H
#define SUN_OPEN_H

#include "gl/gl_includes.h"
#include "late_reads.h"
#include <array>
#include <optional>

// The sun's share in the open (plan weather-sunlight), 0 to 1: the depth buffer sampled round the sun's point on the
// screen, a hill, a house or a tree in front hiding it. In play the depth is read late (plan sun-glare-stall): into a
// ring of pixel buffers with a fence each, one to three frames behind, so the CPU never waits for the GPU. Owns its GL
// objects: freed with it, not copied.
class SunOpen {
  public:
	// The window's pixels to sample.
	struct Rect {
		int x = 0, y = 0, w = 0, h = 0;
	};

	// `atOnce`: read in the same frame, waiting for the GPU (a scenario run, --shot: the GPU's pace never
	// changes their picture).
	explicit SunOpen(bool atOnce) : atOnce_(atOnce) {}
	~SunOpen();
	SunOpen(const SunOpen&) = delete;
	SunOpen& operator=(const SunOpen&) = delete;

	// Right after the view is drawn (its depth). `rect`: round the sun; none off the screen (the sun is open then).
	[[nodiscard]] float share(const std::optional<Rect>& rect, const LateReads::View& view);
	// The view has no sun to look at: the next share starts anew.
	void drop() { reads_.drop(); }

  private:
	struct Read {
		GLuint buffer = 0;
		GLsync fence = nullptr;
		Rect rect;
	};
	bool atOnce_;
	LateReads reads_;
	std::array<Read, LateReads::SLOTS> ring_{};

	void start(Read& read, const Rect& rect);
	[[nodiscard]] static std::optional<float> finish(const Read& read);
};

#endif
