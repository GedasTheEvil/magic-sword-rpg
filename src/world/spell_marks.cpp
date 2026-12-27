#include "spell_marks.h"
#include "decor_row.h"
#include "tables.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

// What a mark's decor blocks (checkIndoor: a mark's decor names its boxes, no model is read).
std::vector<Obstacle> boxesOf(const Tables& tables, const std::string& decor, const IndoorMark& m) {
	std::vector<Obstacle> out;
	const DecorRow* row = decor.empty() ? nullptr : tables.decorRow(decor);
	if (row != nullptr && row->box.solid)
		for (const CollisionBox& box : row->box.boxes)
			out.push_back({box, m.x, m.y, m.z, m.yawDeg, true, true});
	return out;
}

} // namespace

SpellMarks::SpellMarks(const IndoorMap& map, const Tables& tables) {
	for (const IndoorMark& line : map.marks) {
		Mark m{
			&line,
			boxesOf(tables, line.decor, line),
			boxesOf(tables, line.becomes, line),
			false,
			line.x,
			line.y,
			line.z
		};
		if (!m.before.empty()) {
			const Obstacle& o = m.before.front();
			const PlanPoint middle = o.world({0.f, 0.f});
			m.x = middle.x;
			m.y = o.y + o.box.height * 0.5f;
			m.z = middle.z;
		}
		marks_.push_back(std::move(m));
	}
}

bool SpellMarks::strike(size_t i) {
	if (std::exchange(marks_[i].struck, true))
		return false;
	fresh_.push_back(i);
	return true;
}

std::vector<size_t> SpellMarks::takeStruck() { return std::exchange(fresh_, {}); }

std::vector<std::string> SpellMarks::open() const {
	std::vector<std::string> out;
	const auto closed = [&](const std::string& door) {
		return std::ranges::any_of(marks_, [&](const Mark& m) {
			return !m.struck && std::ranges::contains(m.line->moves, door);
		});
	};
	for (const Mark& m : marks_)
		for (const std::string& door : m.line->moves)
			if (!closed(door) && !std::ranges::contains(out, door))
				out.push_back(door);
	return out;
}

int SpellMarks::at(float x, float y, float z, float slack) const {
	for (size_t i = 0; i < marks_.size(); i++) {
		if (marks_[i].struck)
			continue;
		for (const Obstacle& o : marks_[i].before)
			if (y >= o.y - slack && y <= o.top() + slack && (o.contains(x, z) || o.pushCircle(x, z, slack)))
				return static_cast<int>(i);
	}
	return -1;
}

int SpellMarks::pick(float ox, float oy, float oz, float dx, float dy, float dz, float range) const {
	int best = -1;
	float nearest = range;
	for (size_t i = 0; i < marks_.size(); i++) {
		if (marks_[i].struck)
			continue;
		for (const Obstacle& o : marks_[i].before)
			if (const std::optional<float> t = o.rayHit(ox, oy, oz, dx, dy, dz); t && *t < nearest) {
				nearest = *t;
				best = static_cast<int>(i);
			}
	}
	return best;
}

bool SpellMarks::between(float ax, float ay, float az, float bx, float by, float bz) const {
	const float dx = bx - ax, dy = by - ay, dz = bz - az;
	const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
	return d > 0.f && pick(ax, ay, az, dx / d, dy / d, dz / d, d) >= 0;
}

void SpellMarks::addObstacles(std::vector<Obstacle>& out) const {
	for (const Mark& m : marks_) {
		const std::vector<Obstacle>& now = m.struck ? m.after : m.before;
		out.insert(out.end(), now.begin(), now.end());
	}
}

void SpellMarks::restore(const std::set<std::string>& struck) {
	for (Mark& m : marks_)
		m.struck = struck.contains(m.line->id);
	fresh_.clear();
}

std::set<std::string> SpellMarks::store() const {
	std::set<std::string> out;
	for (const Mark& m : marks_)
		if (m.struck)
			out.insert(m.line->id);
	return out;
}
