#include "sun_open.h"

#include "frame_timer.h"
#include "gl/gl_context.h"
#include <cstddef>
#include <vector>

namespace {

constexpr int STEP = 3; // the samples lie STEP pixels apart

std::size_t pixels(const SunOpen::Rect& rect) {
	return static_cast<std::size_t>(rect.w) * static_cast<std::size_t>(rect.h);
}

// The samples with nothing drawn in front of the far plane, of all.
float openShare(const float* depth, const SunOpen::Rect& rect) {
	int open = 0, all = 0;
	for (int y = 0; y < rect.h; y += STEP)
		for (int x = 0; x < rect.w; x += STEP, all++)
			open +=
				depth[static_cast<std::size_t>(y) * static_cast<std::size_t>(rect.w) + static_cast<std::size_t>(x)] >=
						1.f
					? 1
					: 0;
	return static_cast<float>(open) / static_cast<float>(all);
}

} // namespace

SunOpen::~SunOpen() {
	if (!glContextCurrent())
		return;
	for (const Read& read : ring_) {
		glDeleteSync(read.fence); // none: ignored
		glDeleteBuffers(1, &read.buffer);
	}
}

float SunOpen::share(const std::optional<Rect>& rect, const LateReads::View& view) {
	const FrameTimer::Scope timed(Perf::Pass::Glare);
	if (atOnce_) {
		if (!rect)
			return 1.f;
		std::vector<float> depth(pixels(*rect));
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
		glReadPixels(rect->x, rect->y, rect->w, rect->h, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
		return openShare(depth.data(), *rect);
	}
	reads_.look(view);
	if (!rect) {
		reads_.known(1.f);
		return reads_.value();
	}
	const auto ready = [this](std::size_t slot) {
		GLint status = GL_UNSIGNALED;
		glGetSynciv(ring_[slot].fence, GL_SYNC_STATUS, 1, nullptr, &status);
		return status == GL_SIGNALED;
	};
	if (const std::optional<std::size_t> slot = reads_.takeReady(ready))
		if (const std::optional<float> open = finish(ring_[*slot]))
			reads_.set(*open);
	if (const std::optional<std::size_t> slot = reads_.ask())
		start(ring_[*slot], *rect);
	return reads_.value();
}

void SunOpen::start(Read& read, const Rect& rect) {
	if (read.buffer == 0)
		glGenBuffers(1, &read.buffer);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, read.buffer);
	// New storage each time: a dropped read may still be writing the old one.
	glBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(pixels(rect) * sizeof(float)), nullptr, GL_STREAM_READ);
	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glReadPixels(rect.x, rect.y, rect.w, rect.h, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0); // the shots read into memory
	glDeleteSync(read.fence);
	read.fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0); // the frame's swap flushes it
	read.rect = rect;
}

std::optional<float> SunOpen::finish(const Read& read) {
	std::vector<float> depth(pixels(read.rect));
	glBindBuffer(GL_PIXEL_PACK_BUFFER, read.buffer);
	glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(depth.size() * sizeof(float)), depth.data());
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	return openShare(depth.data(), read.rect);
}
