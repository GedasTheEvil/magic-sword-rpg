// Plan perf-tools: the frame-time numbers, the FPS overlay's levels, texts and layout, a benchmark's report, and the
// benchmark scripts themselves.
#include "../../external/doctest/doctest.h"
#include "../../src/core/perf_stats.h"
#include "../../src/core/scenario_script.h"
#include "../../src/render/frame_timer.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using Perf::FrameSample;
using Perf::Level;
using Perf::Pass;

namespace {

FrameSample frameOf(float ms, float decorGpu, bool gpu = true) {
	FrameSample f;
	f.frameMs = ms;
	f.gpu = gpu;
	f.at(Pass::Update) = {1.f, 0.f, 0.f, 0.f};
	f.at(Pass::Decor) = {2.f, decorGpu, 100.f, 50000.f};
	f.at(Pass::Overlay) = {30.f, 30.f, 9.f, 9.f};
	f.at(Pass::Swap) = {40.f, 0.f, 0.f, 0.f};
	return f;
}

} // namespace

TEST_CASE("perf: every pass has its own label and id") {
	std::set<std::string> labels, ids;
	for (std::size_t i = 0; i < Perf::PASSES; i++) {
		labels.insert(Perf::passLabel(static_cast<Pass>(i)));
		ids.insert(Perf::passId(static_cast<Pass>(i)));
	}
	CHECK(labels.size() == Perf::PASSES);
	CHECK(ids.size() == Perf::PASSES);
}

TEST_CASE("perf: a summary's least, mean, 95th percentile and most") {
	std::vector<float> values;
	for (int i = 100; i > 0; i--)
		values.push_back(static_cast<float>(i));
	const Perf::Summary s = Perf::summarize(values);
	CHECK(s.min == 1.f);
	CHECK(s.avg == doctest::Approx(50.5));
	CHECK(s.p95 == 95.f);
	CHECK(s.max == 100.f);
	CHECK(Perf::summarize({3.f}).p95 == 3.f);
	CHECK(Perf::summarize({}).max == 0.f);
}

TEST_CASE("perf: the last second's frames alone, the average and the worst") {
	Perf::LastSecond last;
	last.add(frameOf(300.f, 0.f));
	for (int i = 0; i < 99; i++)
		last.add(frameOf(10.f, 0.f));
	CHECK(last.worstMs() == 10.f); // the slow one is over a second ago
	CHECK(last.averageMs() == doctest::Approx(10.f));
	last.add(frameOf(50.f, 0.f));
	CHECK(last.worstMs() == 50.f);
	last.add(frameOf(4000.f, 0.f)); // longer than a second: still shown
	CHECK(last.frames().size() == 1);
	CHECK(last.averageMs() == 4000.f);
}

TEST_CASE("perf: averages, the GPU's over the frames that have it; the costliest is no wait and no overlay") {
	const FrameSample mean = Perf::average({frameOf(10.f, 6.f), frameOf(20.f, 0.f, false), frameOf(30.f, 8.f)});
	CHECK(mean.frameMs == doctest::Approx(20.f));
	CHECK(mean.gpu);
	CHECK(mean.at(Pass::Decor).gpuMs == doctest::Approx(7.f));
	CHECK(mean.at(Pass::Decor).cpuMs == doctest::Approx(2.f));
	CHECK(Perf::costliest(mean) == Pass::Decor);
	CHECK(Perf::total(mean).cpuMs == doctest::Approx(33.f)); // all but the swap's wait
	CHECK_FALSE(Perf::average({}).gpu);
}

TEST_CASE("perf: the key steps off, FPS, passes, off; the option keeps the passes") {
	CHECK(Perf::nextLevel(Level::Off) == Level::Fps);
	CHECK(Perf::nextLevel(Level::Fps) == Level::Passes);
	CHECK(Perf::nextLevel(Level::Passes) == Level::Off);
	CHECK(Perf::levelFor(true, Level::Off) == Level::Fps);
	CHECK(Perf::levelFor(true, Level::Passes) == Level::Passes);
	CHECK(Perf::levelFor(false, Level::Passes) == Level::Off);
}

TEST_CASE("perf: the overlay's text and its place in the corner at every window shape") {
	Perf::LastSecond last;
	for (int i = 0; i < 10; i++)
		last.add(frameOf(i == 3 ? 40.f : 20.f, 6.f));
	CHECK(Perf::overlayText(last, Level::Off).fps.empty());
	const Perf::OverlayText fps = Perf::overlayText(last, Level::Fps);
	CHECK(fps.fps == "45 FPS");
	CHECK(fps.frame == "22.0 ms, worst 40.0");
	CHECK(fps.rows.empty());
	const Perf::OverlayText passes = Perf::overlayText(last, Level::Passes);
	REQUIRE(passes.costliest > 0);
	CHECK(
		passes.rows[static_cast<std::size_t>(passes.costliest)] ==
		std::array<std::string, 5>{"Decor", "2.00", "6.00", "100", "50.0k"}
	);
	CHECK(passes.rows.size() == 6); // the heading, the four that did something, the sum: no empty Water row
	for (const Perf::OverlayText& text : {fps, passes})
		for (const float w : {133.f, 178.f, 233.f}) // 4:3, 16:9, 21:9
			for (const float h : {77.f, 100.f, 143.f}) {
				const Perf::OverlayLayout l = Perf::overlayLayout(text, w, h);
				CHECK(l.panel.within({w / 2, 0.f, w / 2, h}));
				CHECK(l.rows.size() == text.rows.size());
				CHECK(l.fps.within(l.panel));
				CHECK(l.frame.within(l.panel));
				for (const ui::Rect& r : l.rows)
					CHECK(r.within(l.panel));
				CHECK(std::ranges::is_sorted(l.columns));
				// Plan building-screen: at the left, clear of a building's action bar.
				const Perf::OverlayLayout left = Perf::overlayLayout(text, w, h, true);
				CHECK(left.panel.within({0.f, 0.f, w / 2, h}));
				CHECK(left.panel.w == doctest::Approx(l.panel.w));
				CHECK(left.fps.within(left.panel));
				for (const ui::Rect& r : left.rows)
					CHECK(r.within(left.panel));
			}
}

TEST_CASE("perf: a benchmark's report: the spot's line, every pass, the marks") {
	Perf::BenchRun run{.name = "forest", .map = "pagirys", .renderer = "Some GPU", .width = 1920, .height = 1080};
	for (int i = 0; i < 20; i++)
		run.frames.push_back(frameOf(10.f, 6.f));
	const std::string text = Perf::benchText(run);
	const std::string head = text.substr(0, text.find('\n'));
	CHECK(head.starts_with("forest"));
	CHECK(head.contains("100.0 FPS"));
	CHECK(head.contains("costliest: Decor (6.00 ms)"));
	CHECK_FALSE(head.contains("CUT SHORT"));
	CHECK(text.contains("1920x1080"));
	CHECK_FALSE(text.contains("Software"));
	CHECK(text.contains(Perf::passLabel(Pass::SunShadows)));
	run.cut = true;
	run.renderer = "llvmpipe (LLVM 20)";
	CHECK(Perf::benchText(run).contains("CUT SHORT"));
	CHECK(Perf::benchText(run).contains("Software"));
	std::istringstream csv(Perf::benchCsv(run));
	std::string line;
	int lines = 0;
	for (; std::getline(csv, line); lines++)
		CHECK(std::ranges::count(line, ',') == 11);
	CHECK(lines == static_cast<int>(Perf::PASSES) + 2); // the heading, the frame, each pass but the overlay, the total
}

TEST_CASE("perf: with the timers off a scope and a draw count nothing") {
	{
		const FrameTimer::Scope timed(Pass::Decor);
		FrameTimer::drew(300);
	}
	FrameTimer::beforeSwap();
	FrameTimer::afterSwap();
	std::vector<FrameSample> frames;
	FrameTimer::take(frames, true);
	CHECK(frames.empty());
}

TEST_CASE("perf: the benchmark scripts: read well, 1500 frames each, no command that can fail") {
	int spots = 0;
	for (const auto& entry : std::filesystem::directory_iterator("tests/bench")) {
		CAPTURE(entry.path().string());
		std::ifstream in(entry.path());
		std::stringstream text;
		text << in.rdbuf();
		std::vector<std::string> errors;
		const std::optional<script::Script> parsed = script::parse(text.str(), errors);
		REQUIRE(parsed);
		int ticks = 0;
		for (std::size_t i = parsed->setupEnd; i < parsed->commands.size(); i++) {
			const script::Command& c = parsed->commands[i];
			CHECK((c.cmd == script::Cmd::Wait || c.cmd == script::Cmd::Hold));
			ticks += c.ticks;
		}
		CHECK(ticks == 1500);
		spots++;
	}
	CHECK(spots >= 4);
}
