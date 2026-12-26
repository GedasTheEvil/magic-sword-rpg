#include "perf_stats.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace Perf {

namespace {

struct PassName {
	const char* label;
	const char* id;
};
// In Pass's order.
constexpr std::array<PassName, PASSES> PASS_NAMES = {{
	{"Game rules", "update"},
	{"Sky", "sky"},
	{"Sun shadows", "sun_shadows"},
	{"Light shadows", "light_shadows"},
	{"Ground, rooms", "ground"},
	{"Decor", "decor"},
	{"Creatures", "creatures"},
	{"Water", "water"},
	{"Effects", "effects"},
	{"Sun glare", "glare"},
	{"UI", "ui"},
	{"Rest", "rest"},
	{"This overlay", "overlay"},
	{"Wait (swap)", "swap"},
}};
static_assert(static_cast<std::size_t>(Pass::Swap) + 1 == PASSES);

constexpr double SECOND_MS = 1000.0;

float cost(const PassSample& p) { return std::max(p.cpuMs, p.gpuMs); }

void add(PassSample& sum, const PassSample& p) {
	sum.cpuMs += p.cpuMs;
	sum.gpuMs += p.gpuMs;
	sum.draws += p.draws;
	sum.triangles += p.triangles;
}

float fpsOf(float ms) { return ms > 0.f ? 1000.f / ms : 0.f; }

// 950, 12.3k, 1.24M.
std::string countText(float n) {
	if (n < 1000.f)
		return std::format("{:.0f}", n);
	return n < 1e6f ? std::format("{:.1f}k", n / 1e3f) : std::format("{:.2f}M", n / 1e6f);
}

std::array<std::string, 5> rowOf(const char* name, const PassSample& p, bool gpu) {
	return {
		name,
		std::format("{:.2f}", p.cpuMs),
		gpu ? std::format("{:.2f}", p.gpuMs) : "-",
		countText(p.draws),
		countText(p.triangles)
	};
}

// One row of a benchmark's tables: a pass (or all of them) over the frames.
struct BenchRow {
	std::string label, id;
	Summary cpu, gpu;
	float draws = 0.f, triangles = 0.f;
};

template <class Get> BenchRow benchRow(std::string label, std::string id, const BenchRun& run, Get get) {
	BenchRow row{std::move(label), std::move(id), {}, {}};
	std::vector<float> cpu, gpu;
	for (const FrameSample& f : run.frames) {
		const PassSample p = get(f);
		cpu.push_back(p.cpuMs);
		if (f.gpu)
			gpu.push_back(p.gpuMs);
		row.draws += p.draws;
		row.triangles += p.triangles;
	}
	const auto n = static_cast<float>(std::max<std::size_t>(run.frames.size(), 1));
	row.draws /= n;
	row.triangles /= n;
	row.cpu = summarize(std::move(cpu));
	row.gpu = summarize(std::move(gpu));
	return row;
}

std::vector<BenchRow> benchRows(const BenchRun& run) {
	std::vector<BenchRow> rows;
	for (std::size_t i = 0; i < PASSES; i++)
		if (static_cast<Pass>(i) != Pass::Overlay)
			rows.push_back(benchRow(PASS_NAMES[i].label, PASS_NAMES[i].id, run, [i](const FrameSample& f) {
				return f.passes[i];
			}));
	rows.push_back(benchRow("All but the wait", "total", run, total));
	return rows;
}

Summary frameTimes(const BenchRun& run) {
	std::vector<float> ms;
	ms.reserve(run.frames.size());
	for (const FrameSample& f : run.frames)
		ms.push_back(f.frameMs);
	return summarize(std::move(ms));
}

bool hasGpu(const BenchRun& run) { return std::ranges::any_of(run.frames, &FrameSample::gpu); }

} // namespace

const char* passLabel(Pass pass) { return PASS_NAMES[static_cast<std::size_t>(pass)].label; }

const char* passId(Pass pass) { return PASS_NAMES[static_cast<std::size_t>(pass)].id; }

PassSample total(const FrameSample& frame) {
	PassSample sum;
	for (std::size_t i = 0; i < PASSES; i++)
		if (static_cast<Pass>(i) != Pass::Swap)
			add(sum, frame.passes[i]);
	return sum;
}

Pass costliest(const FrameSample& frame) {
	Pass best = Pass::Update;
	for (std::size_t i = 0; i < PASSES; i++) {
		const auto pass = static_cast<Pass>(i);
		if (pass != Pass::Overlay && pass != Pass::Swap && cost(frame.passes[i]) > cost(frame.at(best)))
			best = pass;
	}
	return best;
}

FrameSample average(const std::deque<FrameSample>& frames) {
	FrameSample sum;
	float withGpu = 0.f;
	for (const FrameSample& f : frames) {
		sum.frameMs += f.frameMs;
		withGpu += f.gpu ? 1.f : 0.f;
		for (std::size_t i = 0; i < PASSES; i++)
			add(sum.passes[i], f.passes[i]);
	}
	const auto n = static_cast<float>(std::max<std::size_t>(frames.size(), 1));
	sum.gpu = withGpu > 0.f;
	sum.frameMs /= n;
	for (PassSample& p : sum.passes) {
		p.cpuMs /= n;
		p.gpuMs /= std::max(withGpu, 1.f);
		p.draws /= n;
		p.triangles /= n;
	}
	return sum;
}

void LastSecond::add(const FrameSample& frame) {
	frames_.push_back(frame);
	ms_ += static_cast<double>(frame.frameMs);
	while (frames_.size() > 1 && ms_ > SECOND_MS) {
		ms_ -= static_cast<double>(frames_.front().frameMs);
		frames_.pop_front();
	}
}

void LastSecond::clear() {
	frames_.clear();
	ms_ = 0.0;
}

float LastSecond::averageMs() const {
	return frames_.empty() ? 0.f : static_cast<float>(ms_ / static_cast<double>(frames_.size()));
}

float LastSecond::worstMs() const {
	float worst = 0.f;
	for (const FrameSample& f : frames_)
		worst = std::max(worst, f.frameMs);
	return worst;
}

Level nextLevel(Level level) {
	switch (level) {
	case Level::Off:
		return Level::Fps;
	case Level::Fps:
		return Level::Passes;
	case Level::Passes:
		break;
	}
	return Level::Off;
}

Level levelFor(bool show, Level level) {
	if (!show)
		return Level::Off;
	return level == Level::Off ? Level::Fps : level;
}

OverlayText overlayText(const LastSecond& last, Level level) {
	OverlayText text;
	if (level == Level::Off)
		return text;
	const float ms = last.averageMs();
	text.fps = std::format("{:.0f} FPS", fpsOf(ms));
	text.frame = std::format("{:.1f} ms, worst {:.1f}", ms, last.worstMs());
	if (level != Level::Passes)
		return text;
	const FrameSample mean = average(last.frames());
	const Pass worst = costliest(mean);
	text.rows.push_back({"", "CPU ms", "GPU ms", "Draws", "Triangles"});
	for (std::size_t i = 0; i < PASSES; i++) {
		const auto pass = static_cast<Pass>(i);
		const PassSample& p = mean.passes[i];
		if (p.draws <= 0.f && cost(p) < 0.005f) // it would show as 0.00: no water, no fire here
			continue;
		if (pass == worst)
			text.costliest = static_cast<int>(text.rows.size());
		text.rows.push_back(rowOf(PASS_NAMES[i].label, p, mean.gpu && pass != Pass::Swap));
	}
	text.rows.push_back(rowOf("All but the wait", total(mean), mean.gpu));
	return text;
}

OverlayLayout overlayLayout(const OverlayText& text, float canvasW, float canvasH, bool left) {
	constexpr float EDGE = 1.f, PAD = 1.2f, FPS_H = 4.f, LINE_H = 3.f;
	constexpr float NARROW = 26.f, WIDE = 64.f;
	constexpr std::array<float, 5> COLUMNS = {0.f, 32.f, 42.f, 50.f, 61.6f};
	OverlayLayout l;
	const float w = text.rows.empty() ? NARROW : WIDE;
	const float h = FPS_H + LINE_H * static_cast<float>(1 + text.rows.size()) + 2 * PAD;
	l.panel = {left ? EDGE : canvasW - EDGE - w, canvasH - EDGE - h, w, h};
	const float x = l.panel.x + PAD, inner = w - 2 * PAD;
	float y = l.panel.y + h - PAD - FPS_H;
	l.fps = {x, y, inner, FPS_H};
	y -= LINE_H;
	l.frame = {x, y, inner, LINE_H};
	for (std::size_t i = 0; i < text.rows.size(); i++) {
		y -= LINE_H;
		l.rows.push_back({x, y, inner, LINE_H});
	}
	for (std::size_t i = 0; i < COLUMNS.size(); i++)
		l.columns[i] = x + COLUMNS[i];
	return l;
}

Summary summarize(std::vector<float> values) {
	if (values.empty())
		return {};
	std::ranges::sort(values);
	double sum = 0.0;
	for (const float v : values)
		sum += static_cast<double>(v);
	const auto n = static_cast<double>(values.size());
	const auto rank = static_cast<std::size_t>(std::ceil(0.95 * n));
	return {values.front(), static_cast<float>(sum / n), values[std::max<std::size_t>(rank, 1) - 1], values.back()};
}

bool softwareRenderer(const std::string& renderer) {
	for (const char* name : {"llvmpipe", "softpipe", "SwiftShader"})
		if (renderer.contains(name))
			return true;
	return false;
}

std::string benchText(const BenchRun& run) {
	const Summary frame = frameTimes(run);
	const bool gpu = hasGpu(run);
	const FrameSample mean = average({run.frames.begin(), run.frames.end()});
	const PassSample all = total(mean);
	const Pass worst = costliest(mean);
	std::string out = std::format(
		"{:<10} {:>6.1f} FPS   frame {:.2f} ms avg, {:.2f} p95, {:.2f} max   CPU {:.2f}   GPU {}   costliest: {} "
		"({:.2f} ms){}\n",
		run.name,
		fpsOf(frame.avg),
		frame.avg,
		frame.p95,
		frame.max,
		all.cpuMs,
		gpu ? std::format("{:.2f}", all.gpuMs) : "not measured",
		passLabel(worst),
		cost(mean.at(worst)),
		run.cut ? "   CUT SHORT" : ""
	);
	double seconds = 0.0;
	for (const FrameSample& f : run.frames)
		seconds += static_cast<double>(f.frameMs) / SECOND_MS;
	out += std::format(
		"  map {}, {} frames in {:.1f} s, {}x{}, VSync off, {}\n",
		run.map,
		run.frames.size(),
		seconds,
		run.width,
		run.height,
		run.renderer
	);
	if (run.cut)
		out += "  Cut short by the time limit: only a part of the path, compare it with care.\n";
	if (softwareRenderer(run.renderer))
		out += "  Software rendering, no GPU: compare only with another such run on this machine.\n";
	out += std::format("  {:<17}{:^30}{:^30}{:>8}{:>11}\n", "", "CPU ms", "GPU ms", "draws", "triangles");
	out += std::format("  {:<17}", "pass");
	for (int i = 0; i < 2; i++)
		out += std::format("{:>7}{:>7}{:>7}{:>7}  ", "min", "avg", "p95", "max");
	out += std::format("{:>8}{:>11}\n", "avg", "avg");
	const auto four = [](const Summary& s) {
		return std::format("{:>7.2f}{:>7.2f}{:>7.2f}{:>7.2f}  ", s.min, s.avg, s.p95, s.max);
	};
	for (const BenchRow& r : benchRows(run))
		out += std::format(
			"  {:<17}{}{}{:>8.0f}{:>11.0f}\n",
			r.label,
			four(r.cpu),
			gpu && r.id != passId(Pass::Swap) ? four(r.gpu) : std::format("{:>7}{:>7}{:>7}{:>7}  ", "-", "-", "-", "-"),
			r.draws,
			r.triangles
		);
	return out;
}

std::string benchCsv(const BenchRun& run) {
	std::string out = "spot,pass,cpu_min,cpu_avg,cpu_p95,cpu_max,gpu_min,gpu_avg,gpu_p95,gpu_max,draws,triangles\n";
	const auto four = [](const Summary& s) {
		return std::format("{:.3f},{:.3f},{:.3f},{:.3f}", s.min, s.avg, s.p95, s.max);
	};
	const bool gpu = hasGpu(run);
	out += std::format("{},frame,{},,,,,,\n", run.name, four(frameTimes(run)));
	for (const BenchRow& r : benchRows(run))
		out += std::format(
			"{},{},{},{},{:.1f},{:.1f}\n",
			run.name,
			r.id,
			four(r.cpu),
			gpu && r.id != passId(Pass::Swap) ? four(r.gpu) : ",,,",
			r.draws,
			r.triangles
		);
	return out;
}

} // namespace Perf
