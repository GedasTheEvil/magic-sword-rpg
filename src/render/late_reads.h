#ifndef LATE_READS_H
#define LATE_READS_H

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>

// Which of the depth reads under way gives the sun's glare its value (plan sun-glare-stall), without GL: a ring of
// reads the GPU finishes a frame or more after they were asked for, in the order asked. render/sun_open.* does them.
class LateReads {
  public:
	static constexpr std::size_t SLOTS = 3;
	// A step past these from one frame to the next is a jump (a trip, a teleport), not a walk or a turn.
	static constexpr float JUMP_METRES = 5.f, JUMP_DEGREES = 30.f;

	// Where a frame is seen from.
	struct View {
		std::string map;
		float x = 0.f, y = 0.f, z = 0.f, yawDeg = 0.f, pitchDeg = 0.f;
	};

	// First each frame: after another map or a jump the old value and the reads under way are dropped.
	void look(const View& view);
	// The newest read that `ready` says is finished; it and the older ones are done with. None ready: none, and the
	// value stays. Asks from the oldest on, up to the first unfinished one: they finish in order.
	[[nodiscard]] std::optional<std::size_t> takeReady(const std::function<bool(std::size_t)>& ready);
	// The slot for this frame's read; none while all are under way (never wait for one).
	[[nodiscard]] std::optional<std::size_t> ask();
	// A value read, or known without a read (the reads under way are older then: known() drops them).
	void set(float value) { value_ = value; }
	void known(float value);
	void drop(); // the value and the reads: the sun is out of the view
	// The last value; 0 before the first: the glare fades in once it is known, it never flashes through a wall.
	[[nodiscard]] float value() const { return value_; }

  private:
	std::optional<View> view_;
	std::size_t next_ = 0; // the slot the next read takes
	std::size_t waiting_ = 0; // the reads under way: the slots before it
	float value_ = 0.f;
};

#endif
