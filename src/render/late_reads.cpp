#include "late_reads.h"

#include <cmath>

namespace {

bool jumped(const LateReads::View& from, const LateReads::View& to) {
	const auto turned = [](float a, float b) { return std::abs(std::remainder(b - a, 360.f)); };
	return from.map != to.map || std::hypot(to.x - from.x, to.y - from.y, to.z - from.z) > LateReads::JUMP_METRES ||
		   turned(from.yawDeg, to.yawDeg) > LateReads::JUMP_DEGREES ||
		   turned(from.pitchDeg, to.pitchDeg) > LateReads::JUMP_DEGREES;
}

} // namespace

void LateReads::look(const View& view) {
	if (view_ && jumped(*view_, view))
		drop();
	view_ = view;
}

std::optional<std::size_t> LateReads::takeReady(const std::function<bool(std::size_t)>& ready) {
	std::optional<std::size_t> newest;
	while (waiting_ > 0) {
		const std::size_t oldest = (next_ + SLOTS - waiting_) % SLOTS;
		if (!ready(oldest))
			break;
		newest = oldest;
		waiting_--;
	}
	return newest;
}

std::optional<std::size_t> LateReads::ask() {
	if (waiting_ == SLOTS)
		return std::nullopt;
	const std::size_t slot = next_;
	next_ = (next_ + 1) % SLOTS;
	waiting_++;
	return slot;
}

void LateReads::known(float value) {
	waiting_ = 0;
	value_ = value;
}

void LateReads::drop() {
	view_.reset();
	known(0.f);
}
