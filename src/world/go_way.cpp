#include "go_way.h"
#include "monsters.h"
#include <cmath>
#include <limits>

using namespace GoTuning;

namespace {

float between(PlanPoint a, PlanPoint b) { return std::hypot(b.x - a.x, b.z - a.z); }

} // namespace

bool GoWay::find(PlanPoint from, PlanPoint goal, float within) {
	way = grid.path(from.x, from.z, goal.x, goal.z, std::numeric_limits<int>::max());
	last = way.empty() ? from : way.front();
	nearest = std::numeric_limits<float>::max();
	still = 0;
	return between(last, goal) <= within;
}

std::optional<float> GoWay::steer(PlanPoint at) {
	const size_t before = way.size();
	while (!way.empty()) {
		const bool goal = way.size() == 1;
		const bool passed = between(at, way.back()) <= (goal ? ARRIVED : PASSED);
		if (!passed && (careful || goal || !grid.straight(at.x, at.z, way[way.size() - 2].x, way[way.size() - 2].z)))
			break;
		way.pop_back();
	}
	if (way.empty())
		return std::nullopt;
	if (way.size() != before)
		nearest = std::numeric_limits<float>::max();
	if (const float left = between(at, way.back()); left < nearest - GAIN) {
		nearest = left;
		still = 0;
	} else
		still++;
	return yawToward(at.x, at.z, way.back().x, way.back().z);
}
