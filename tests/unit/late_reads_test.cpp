// The sun's glare read late (plan sun-glare-stall): which of the depth reads under way gives the value, without GL.
#include "../../external/doctest/doctest.h"
#include "../../src/render/late_reads.h"
#include <array>
#include <cstddef>
#include <optional>

namespace {

// A GPU that finishes a read when told to.
struct Gpu {
	std::array<bool, LateReads::SLOTS> done{};
	[[nodiscard]] std::optional<std::size_t> take(LateReads& reads) const {
		return reads.takeReady([this](std::size_t slot) { return done[slot]; });
	}
};

const LateReads::View DAWN{.map = "belozersk", .x = 207.f, .y = 3.f, .z = 273.f, .yawDeg = 90.f, .pitchDeg = 0.f};

} // namespace

TEST_CASE("sun-glare-stall: the newest finished read is taken, the older ones are done with") {
	LateReads reads;
	Gpu gpu;
	const std::size_t first = reads.ask().value(), second = reads.ask().value(), third = reads.ask().value();
	gpu.done[first] = gpu.done[second] = true;
	CHECK(gpu.take(reads) == second);
	CHECK(gpu.take(reads) == std::nullopt); // the first is older than the value shown
	gpu.done[third] = true;
	CHECK(gpu.take(reads) == third);
	CHECK(gpu.take(reads) == std::nullopt);
}

TEST_CASE("sun-glare-stall: none finished: no wait, the last value stays") {
	LateReads reads;
	const Gpu gpu;
	reads.look(DAWN);
	reads.set(0.6f);
	for (std::size_t i = 0; i < LateReads::SLOTS; i++)
		CHECK(reads.ask().has_value());
	CHECK(reads.ask() == std::nullopt); // all under way: this frame asks for none
	CHECK(gpu.take(reads) == std::nullopt);
	reads.look(DAWN);
	CHECK(reads.value() == 0.6f);
}

TEST_CASE("sun-glare-stall: a slot is free again once its read is taken, round the ring") {
	LateReads reads;
	Gpu gpu;
	for (int frame = 0; frame < 10; frame++) {
		const std::optional<std::size_t> slot = reads.ask();
		REQUIRE(slot.has_value());
		gpu.done = {};
		CHECK(gpu.take(reads) == std::nullopt);
		gpu.done[*slot] = true;
		CHECK(gpu.take(reads) == slot);
	}
}

TEST_CASE("sun-glare-stall: another map or a jump of the view drops the value and the reads under way") {
	LateReads::View to = DAWN;
	bool dropped = true;
	SUBCASE("another map") { to.map = "pagirys"; }
	SUBCASE("a teleport") { to.x += LateReads::JUMP_METRES + 1.f; }
	SUBCASE("turned round") { to.yawDeg += 180.f; }
	SUBCASE("looked up at once") { to.pitchDeg += LateReads::JUMP_DEGREES + 1.f; }
	SUBCASE("a step and a turn: kept") {
		to.x += 0.5f;
		to.yawDeg += 5.f;
		dropped = false;
	}
	SUBCASE("the same yaw a full turn on: kept") {
		to.yawDeg += 361.f;
		dropped = false;
	}
	LateReads reads;
	Gpu gpu;
	reads.look(DAWN);
	reads.set(0.6f);
	const std::size_t slot = reads.ask().value();
	reads.look(to);
	gpu.done[slot] = true;
	CHECK(reads.value() == (dropped ? 0.f : 0.6f));
	CHECK(gpu.take(reads).has_value() == !dropped);
}

TEST_CASE("sun-glare-stall: a value known without a read is newer than those under way") {
	LateReads reads;
	Gpu gpu;
	gpu.done[reads.ask().value()] = true;
	reads.known(1.f); // the sun off the screen
	CHECK(gpu.take(reads) == std::nullopt);
	CHECK(reads.value() == 1.f);
}
