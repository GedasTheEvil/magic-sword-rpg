#include "frame_timer.h"

#include "gl/gl_context.h"
#include "gl/gl_includes.h"
#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <utility>

bool FrameTimer::detail::gPasses = false;

namespace {

using Clock = std::chrono::steady_clock;
using Perf::FrameSample;
using Perf::Pass;

constexpr std::size_t IN_FLIGHT = 6; // frames whose queries may wait for the GPU; one more: the oldest goes without
constexpr std::size_t MAX_KEPT = 4096; // finished frames nobody takes (a loading screen's): the older ones go

// A frame being drawn, or drawn and waiting for its queries. The query objects are kept for the frames after it.
struct Slot {
	FrameSample sample;
	std::vector<GLuint> queries;
	std::vector<Pass> passes; // one per query used this frame
};

FrameTimer::Mode gMode = FrameTimer::Mode::Off, gWanted = FrameTimer::Mode::Off;
std::array<Slot, IN_FLIGHT> gSlots;
std::size_t gCurrent = 0; // the slot of the frame being drawn
std::size_t gWaiting = 0; // the frames before it that wait
std::vector<FrameSample> gDone;
std::vector<Pass> gStack; // the open scopes
Pass gPass = Pass::Rest; // the one time goes to now
bool gGpu = false; // the driver counts GPU time
Clock::time_point gPassStart, gSwapStart;
std::optional<Clock::time_point> gFrameStart; // the last swap's end; none on the first frame after a mode change

float msBetween(Clock::time_point from, Clock::time_point to) {
	return std::chrono::duration<float, std::milli>(to - from).count();
}

void begin(Pass pass) {
	gPass = pass;
	gPassStart = Clock::now();
	if (!gGpu)
		return;
	Slot& s = gSlots[gCurrent];
	if (s.passes.size() == s.queries.size()) {
		GLuint id = 0;
		glGenQueries(1, &id);
		s.queries.push_back(id);
	}
	glBeginQuery(GL_TIME_ELAPSED, s.queries[s.passes.size()]);
	s.passes.push_back(pass);
}

void end() {
	if (gGpu)
		glEndQuery(GL_TIME_ELAPSED);
	gSlots[gCurrent].sample.at(gPass).cpuMs += msBetween(gPassStart, Clock::now());
}

void keep(const FrameSample& sample) {
	if (gDone.size() >= MAX_KEPT)
		gDone.erase(gDone.begin(), gDone.begin() + MAX_KEPT / 2);
	gDone.push_back(sample);
}

Slot& oldest() { return gSlots[(gCurrent + IN_FLIGHT - gWaiting) % IN_FLIGHT]; }

// The oldest waiting frame's queries read; false when the GPU has not finished it (`wait`: it is waited for).
bool collect(bool wait) {
	Slot& s = oldest();
	if (!s.passes.empty()) {
		GLint ready = GL_FALSE;
		glGetQueryObjectiv(s.queries[s.passes.size() - 1], GL_QUERY_RESULT_AVAILABLE, &ready);
		if (ready == GL_FALSE && !wait)
			return false;
		for (std::size_t i = 0; i < s.passes.size(); i++) {
			GLuint64 ns = 0;
			glGetQueryObjectui64v(s.queries[i], GL_QUERY_RESULT, &ns);
			s.sample.at(s.passes[i]).gpuMs += static_cast<float>(static_cast<double>(ns) / 1e6);
		}
		s.sample.gpu = true;
	}
	keep(s.sample);
	gWaiting--;
	return true;
}

// The frame just swapped joins the waiting ones; the next one gets a slot.
void nextSlot() {
	gCurrent = (gCurrent + 1) % IN_FLIGHT;
	gWaiting++;
	while (gWaiting > 0 && collect(false)) {
	}
	if (gWaiting == IN_FLIGHT) { // the GPU is that far behind: the oldest goes without its times, its queries reused
		keep(oldest().sample);
		gWaiting--;
	}
}

void clearSlot() {
	gSlots[gCurrent].sample = {};
	gSlots[gCurrent].passes.clear();
}

void applyMode() {
	gMode = gWanted;
	FrameTimer::detail::gPasses = gMode == FrameTimer::Mode::Passes;
	gFrameStart.reset();
	gWaiting = 0;
	gDone.clear();
	gGpu = false;
	if (!FrameTimer::detail::gPasses)
		return;
	GLint bits = 0;
	glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
	gGpu = bits > 0;
}

} // namespace

void FrameTimer::setMode(Mode mode) { gWanted = mode; }

void FrameTimer::beforeSwap() {
	if (gMode == Mode::Off)
		return;
	if (detail::gPasses && gFrameStart)
		end();
	gSwapStart = Clock::now();
}

void FrameTimer::afterSwap() {
	const bool change = gMode != gWanted && gStack.empty();
	if (gMode == Mode::Off && !change)
		return;
	const Clock::time_point now = Clock::now();
	if (change)
		applyMode();
	else if (gFrameStart) {
		FrameSample& s = gSlots[gCurrent].sample;
		s.frameMs = msBetween(*gFrameStart, now);
		if (detail::gPasses) {
			s.at(Pass::Swap).cpuMs += msBetween(gSwapStart, now);
			nextSlot();
		} else
			keep(s);
	}
	if (gMode == Mode::Off)
		return;
	gFrameStart = now;
	clearSlot();
	if (detail::gPasses)
		begin(gStack.empty() ? Pass::Rest : gStack.back()); // a loading screen's swap: inside its caller's scope
}

void FrameTimer::take(std::vector<FrameSample>& out, bool wait) {
	while (wait && gWaiting > 0)
		collect(true);
	out.insert(out.end(), gDone.begin(), gDone.end());
	gDone.clear();
}

void FrameTimer::release() {
	if (detail::gPasses && gGpu && gFrameStart && glContextCurrent())
		glEndQuery(GL_TIME_ELAPSED);
	for (Slot& s : gSlots) {
		if (!s.queries.empty() && glContextCurrent())
			glDeleteQueries(static_cast<GLsizei>(s.queries.size()), s.queries.data());
		s = {};
	}
	gMode = gWanted = Mode::Off;
	detail::gPasses = false;
	gFrameStart.reset();
	gWaiting = 0;
	gStack.clear();
	gDone.clear();
}

void FrameTimer::detail::enter(Pass pass) {
	end();
	gStack.push_back(pass);
	begin(pass);
}

void FrameTimer::detail::leave() {
	end();
	gStack.pop_back();
	begin(gStack.empty() ? Pass::Rest : gStack.back());
}

void FrameTimer::detail::count(int vertices) {
	Perf::PassSample& p = gSlots[gCurrent].sample.at(gPass);
	const int triangles = vertices / 3;
	p.draws += 1.f;
	p.triangles += static_cast<float>(triangles);
}
