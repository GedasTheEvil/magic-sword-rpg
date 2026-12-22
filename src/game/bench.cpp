#include "bench.h"

#include "../core/perf_stats.h"
#include "../render/frame_timer.h"
#include "../render/gl/gl_includes.h"
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <optional>
#include <print>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;
constexpr const char* OUT_DIR = "tests/out/bench/";
constexpr std::size_t WARM_UP_FRAMES = 60; // not counted: the driver's first draws, the caches (the scripts wait too)
constexpr std::chrono::seconds WARM_UP_LIMIT{5}; // the warm-up of a slow machine
constexpr std::chrono::seconds TIME_LIMIT{25}; // a slow machine: a part of the path (tools/bench.sh: 2 minutes in all)

struct Running {
	Perf::BenchRun run;
	std::size_t toSkip = WARM_UP_FRAMES;
	std::optional<Clock::time_point> since; // the first frame in the game
};
std::optional<Running> gBench;

void take(Running& bench, bool wait) {
	std::vector<Perf::FrameSample> fresh;
	FrameTimer::take(fresh, wait);
	for (const Perf::FrameSample& f : fresh)
		if (bench.toSkip > 0)
			bench.toSkip--;
		else
			bench.run.frames.push_back(f);
}

bool write(const std::string& path, const std::string& text) {
	std::ofstream out(path, std::ios::binary);
	out << text;
	out.close();
	return !out.fail();
}

} // namespace

void Bench::start(const std::string& script) {
	gBench.emplace();
	gBench->run.name = std::filesystem::path(script).stem().string();
	if (const GLubyte* renderer = glGetString(GL_RENDERER); renderer != nullptr)
		gBench->run.renderer = reinterpret_cast<const char*>(renderer);
	FrameTimer::setMode(FrameTimer::Mode::Passes);
}

bool Bench::running() { return gBench.has_value(); }

bool Bench::over(const std::string& map, int width, int height) {
	if (!gBench)
		return false;
	if (!gBench->since) { // the loading screen's frames go
		std::vector<Perf::FrameSample> loading;
		FrameTimer::take(loading, true);
		gBench->since = Clock::now();
		return false;
	}
	take(*gBench, false);
	if (Clock::now() - *gBench->since > WARM_UP_LIMIT)
		gBench->toSkip = 0;
	gBench->run.map = map;
	gBench->run.width = width;
	gBench->run.height = height;
	gBench->run.cut = Clock::now() - *gBench->since > TIME_LIMIT;
	return gBench->run.cut;
}

int Bench::finish(int status) {
	if (!gBench)
		return status;
	take(*gBench, true);
	const Perf::BenchRun run = std::move(gBench->run);
	gBench.reset();
	if (run.frames.empty()) {
		std::println(stderr, "bench {}: no frame measured", run.name);
		return 1;
	}
	std::error_code ec;
	std::filesystem::create_directories(OUT_DIR, ec);
	const std::string text = Perf::benchText(run), path = OUT_DIR + run.name;
	if (!write(path + ".txt", text) || !write(path + ".csv", Perf::benchCsv(run))) {
		std::println(stderr, "bench {}: cannot write {}.txt", run.name, path);
		return 1;
	}
	std::print("{}", text.substr(0, text.find('\n') + 1));
	return status;
}
