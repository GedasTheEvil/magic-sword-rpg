#ifndef PERF_STATS_H
#define PERF_STATS_H

// The performance numbers without GL (plan perf-tools): the parts a frame's time is split into, one frame's numbers,
// the last second's averages, a benchmark run's statistics and its report, the FPS overlay's texts and layout.
// render/frame_timer.h measures; game/fps_overlay.h shows them, game/bench.h writes them. docs/development.md,
// Performance.

#include "ui_layout.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace Perf {

// What a frame's time goes to; every moment of a frame belongs to one of them. A new one: a row in PASS_NAMES too.
enum class Pass : std::uint8_t {
	Update, // the game's rules: the party, the monsters, the screens' clocks
	Sky,
	SunShadows, // the sun's cascades, the casters' gathering outdoors
	LightShadows, // the lights' cube maps, the casters' gathering indoors
	Ground, // a region's terrain, an indoor map's rooms
	Decor, // the placed models: trees, houses, furniture, forage plants
	Creatures, // the monsters and the villagers
	Water,
	Effects, // flames, spells, rain and snow
	Glare, // the depth read back round the sun: the CPU waits for the GPU
	Ui, // the party bar, the screens, the minimap
	Rest, // events, the lights' setup, brightness, what no other row holds
	Overlay, // the FPS overlay itself
	Swap, // the wait for the display (VSync) or for the GPU to catch up; CPU only
};
constexpr std::size_t PASSES = 14;
[[nodiscard]] const char* passLabel(Pass pass); // "Sun shadows"
[[nodiscard]] const char* passId(Pass pass); // "sun_shadows": the CSV's

struct PassSample {
	float cpuMs = 0.f, gpuMs = 0.f;
	float draws = 0.f, triangles = 0.f; // floats: an average is one too
};
struct FrameSample {
	float frameMs = 0.f; // from one swap's end to the next one's
	bool gpu = false; // the gpuMs were measured
	std::array<PassSample, PASSES> passes{};
	[[nodiscard]] PassSample& at(Pass pass) { return passes[static_cast<std::size_t>(pass)]; }
	[[nodiscard]] const PassSample& at(Pass pass) const { return passes[static_cast<std::size_t>(pass)]; }
};
// All passes together, without the swap's wait.
[[nodiscard]] PassSample total(const FrameSample& frame);
// The pass that takes the most time, on the CPU or the GPU (they run side by side); never the overlay nor the swap.
[[nodiscard]] Pass costliest(const FrameSample& frame);
// The passes' averages over the frames (gpuMs over those that have it), frameMs too.
[[nodiscard]] FrameSample average(const std::deque<FrameSample>& frames);

// The frames of the last second (at least one: a frame longer than that).
class LastSecond {
  public:
	void add(const FrameSample& frame);
	void clear();
	[[nodiscard]] const std::deque<FrameSample>& frames() const { return frames_; }
	[[nodiscard]] float averageMs() const;
	[[nodiscard]] float worstMs() const;

  private:
	std::deque<FrameSample> frames_;
	double ms_ = 0.0;
};

// ---- the overlay ----
enum class Level : std::uint8_t { Off, Fps, Passes };
// The key's next level: off, FPS, the passes, off.
[[nodiscard]] Level nextLevel(Level level);
// The level once Options' "Show FPS" is `show`: the passes stay if they are on.
[[nodiscard]] Level levelFor(bool show, Level level);

struct OverlayText {
	std::string fps, frame; // "143 FPS", "7.0 ms, worst 9.1"
	// Level::Passes: the heading, a row a pass that did something, all together; pass, CPU, GPU, draws, triangles.
	std::vector<std::array<std::string, 5>> rows;
	int costliest = -1; // its row; -1 none
};
[[nodiscard]] OverlayText overlayText(const LastSecond& last, Level level);

// On the HUD's square canvas (y up), in the top right corner, or the left one (a building's screen has its name right).
struct OverlayLayout {
	ui::Rect panel{};
	ui::Rect fps{}, frame{};
	std::vector<ui::Rect> rows;
	std::array<float, 5> columns{}; // the first: the names' left edge; the others: the numbers' right edges
};
[[nodiscard]] OverlayLayout overlayLayout(const OverlayText& text, float canvasW, float canvasH, bool left = false);

// ---- a benchmark run ----
struct Summary {
	float min = 0.f, avg = 0.f, p95 = 0.f, max = 0.f;
};
// p95: 95 of 100 values are no larger (the nearest rank). Zeros for no values.
[[nodiscard]] Summary summarize(std::vector<float> values);

struct BenchRun {
	std::string name; // the spot: the script's file name
	std::string map;
	std::string renderer; // GL_RENDERER
	int width = 0, height = 0; // the window's pixels
	bool cut = false; // stopped by the time limit before the path's end
	std::vector<FrameSample> frames;
};
// No GPU in it: its numbers compare only with others of the same kind.
[[nodiscard]] bool softwareRenderer(const std::string& renderer);
// The first line sums the spot up on its own (tools/bench.sh gathers them), then the table of passes.
[[nodiscard]] std::string benchText(const BenchRun& run);
[[nodiscard]] std::string benchCsv(const BenchRun& run);

} // namespace Perf

#endif
