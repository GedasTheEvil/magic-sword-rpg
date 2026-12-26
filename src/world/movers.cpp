#include "movers.h"

#include <algorithm>
#include <cmath>

namespace {

using BodyTuning::HEIGHT;
using BodyTuning::RADIUS;
using BodyTuning::STEP;

constexpr float EPS = 0.001f;

float distanceToSegment(PlanPoint a, PlanPoint b, float x, float z) {
	const float dx = b.x - a.x, dz = b.z - a.z;
	const float len2 = dx * dx + dz * dz;
	const float t = len2 > 0.f ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / len2, 0.f, 1.f) : 0.f;
	return std::hypot(x - (a.x + t * dx), z - (a.z + t * dz));
}

// The body's circle over the sector in plan.
bool overPlan(const Sector& s, const Body& body) {
	if (s.contains(body.x, body.z))
		return true;
	for (size_t e = 0; e < s.points.size(); e++)
		if (distanceToSegment(s.points[e], s.edgeEnd(e), body.x, body.z) < RADIUS - EPS)
			return true;
	return false;
}

} // namespace

MapMovers::MapMovers(IndoorMap& map) : map(map) {
	for (size_t i = 0; i < map.movers.size(); i++) {
		const IndoorMover& m = map.movers[i];
		sectorOf.push_back(static_cast<size_t>(std::max(map.sectorIndex(m.sector), 0)));
		states_.push_back({m.from, MoverPhase::AtFrom, 0.f});
		setHeight(i, m.from);
	}
	for (size_t i = 0; i < map.switches.size(); i++) {
		const IndoorSwitch& sw = map.switches[i];
		const Sector* s = map.sector(sw.sector);
		if (s == nullptr || sw.edge < 0 || static_cast<size_t>(sw.edge) >= s->points.size())
			continue;
		spots.push_back(wallSpot(*s, static_cast<size_t>(sw.edge)));
		actions.push_back({static_cast<int>(i), 0});
	}
	for (size_t i = 0; i < map.movers.size(); i++) {
		if (map.movers[i].trigger != MoverTrigger::Use)
			continue;
		for (const DoorSpot& face : moverFaces(map, i)) {
			spots.push_back(face);
			actions.push_back({-1, i});
		}
	}
}

std::string moverKey(const IndoorMover& mover) {
	return mover.sector + (mover.part == MoverPart::Floor ? ":floor" : ":ceil");
}

void MapMovers::restore(const MoverStates& saved) {
	for (size_t i = 0; i < map.movers.size(); i++) {
		const IndoorMover& m = map.movers[i];
		const auto it = saved.find(moverKey(m));
		if (it == saved.end())
			continue;
		states_[i] = it->second;
		setHeight(i, std::clamp(it->second.height, std::min(m.from, m.to), std::max(m.from, m.to)));
	}
}

MoverStates MapMovers::store() const {
	MoverStates out;
	for (size_t i = 0; i < map.movers.size(); i++)
		out[moverKey(map.movers[i])] = states_[i];
	return out;
}

std::vector<DoorSpot> moverFaces(const IndoorMap& map, size_t mover) {
	std::vector<DoorSpot> faces;
	const int index = map.sectorIndex(map.movers[mover].sector);
	if (index < 0)
		return faces;
	const Sector& own = map.sectors[static_cast<size_t>(index)];
	for (const Sector& other : map.sectors) {
		if (&other == &own)
			continue;
		for (size_t f = 0; f < other.points.size(); f++)
			if (other.joinsAt(f, own))
				faces.push_back(wallSpot(other, f));
	}
	return faces;
}

void MapMovers::setHeight(size_t i, float height) {
	Sector& s = map.sectors[sectorOf[i]];
	(map.movers[i].part == MoverPart::Floor ? s.floor : s.ceiling).height = height;
	states_[i].height = height;
}

Triggered MapMovers::trigger(size_t i, const Carries& carries) {
	const IndoorMover& m = map.movers[i];
	if (!m.key.empty() && !carries(m.key))
		return {Triggered::Result::Locked, m.key};
	MoverState& st = states_[i];
	if (m.secret && (st.phase == MoverPhase::AtTo || st.phase == MoverPhase::ToTo))
		return {}; // plan traps-secret-doors: opened once, for good
	st.phase = st.phase == MoverPhase::AtFrom || st.phase == MoverPhase::ToFrom ? MoverPhase::ToTo : MoverPhase::ToFrom;
	return {Triggered::Result::Moved, m.key, st.phase == MoverPhase::ToTo};
}

void MapMovers::open(const std::vector<std::string>& sectors) {
	for (size_t i = 0; i < map.movers.size(); i++)
		if (std::ranges::contains(sectors, map.movers[i].sector) && states_[i].phase != MoverPhase::AtTo)
			states_[i].phase = MoverPhase::ToTo;
}

int MapMovers::switchInReach(const Body& body, float yawDeg) const {
	const int at = doorInReach(spots, body, yawDeg);
	return at < 0 ? -1 : actions[static_cast<size_t>(at)].switchIndex;
}

int MapMovers::secretInReach(const Body& body, float yawDeg) const {
	const int at = doorInReach(spots, body, yawDeg);
	if (at < 0 || actions[static_cast<size_t>(at)].switchIndex >= 0)
		return -1;
	const size_t mover = actions[static_cast<size_t>(at)].mover;
	return map.movers[mover].secret && states_[mover].phase == MoverPhase::AtFrom ? static_cast<int>(mover) : -1;
}

Triggered MapMovers::use(const Body& body, float yawDeg, const Carries& carries) {
	const int at = doorInReach(spots, body, yawDeg);
	if (at >= 0) {
		const SpotAction& action = actions[static_cast<size_t>(at)];
		if (action.switchIndex < 0)
			return trigger(action.mover, carries);
		Triggered out;
		for (const std::string& id : map.switches[static_cast<size_t>(action.switchIndex)].moves)
			for (size_t i = 0; i < map.movers.size(); i++) {
				if (map.movers[i].sector != id)
					continue;
				const Triggered t = trigger(i, carries);
				if (out.result != Triggered::Result::Locked)
					out = t;
			}
		return out;
	}
	for (size_t i = 0; i < map.movers.size(); i++)
		if (map.movers[i].trigger == MoverTrigger::Use && body.sector == static_cast<int>(sectorOf[i]))
			return trigger(i, carries);
	return {};
}

bool MapMovers::squeezes(size_t i, float height, const Body& body) const {
	const IndoorMover& m = map.movers[i];
	const Sector& s = map.sectors[sectorOf[i]];
	const float old = states_[i].height;
	if (!overPlan(s, body))
		return false;
	const float shift = height - old;
	if (m.part == MoverPart::Ceiling) {
		if (shift >= 0.f)
			return false; // opening
		const float ceiling = s.ceilingAt(body.x, body.z);
		const bool under = body.feet < ceiling + EPS && body.feet > s.floorAt(body.x, body.z) - STEP;
		return under && body.feet + HEIGHT > ceiling + shift;
	}
	const float floor = s.floorAt(body.x, body.z);
	const bool riding = body.grounded && body.sector == static_cast<int>(sectorOf[i]);
	if (riding)
		return shift > 0.f && floor + shift + HEIGHT > s.ceilingAt(body.x, body.z);
	// Coming down on the party under it (a lift over a room).
	return shift < 0.f && body.feet < floor - EPS && body.feet + HEIGHT > floor + shift;
}

MapMovers::Update MapMovers::update(Body& body, float seconds, const Carries& carries) {
	Update out;
	if (body.grounded && body.sector != lastSector) {
		if (lastSector != -2)
			for (size_t i = 0; i < map.movers.size(); i++)
				if (map.movers[i].trigger == MoverTrigger::Step && body.sector == static_cast<int>(sectorOf[i]))
					out.stepped = trigger(i, carries);
		lastSector = body.sector;
	}
	for (size_t i = 0; i < map.movers.size(); i++) {
		const IndoorMover& m = map.movers[i];
		MoverState& st = states_[i];
		if (st.phase == MoverPhase::AtTo && m.returnSeconds) {
			st.waited += seconds;
			if (st.waited >= *m.returnSeconds)
				st.phase = MoverPhase::ToFrom;
		}
		if (st.phase != MoverPhase::ToTo && st.phase != MoverPhase::ToFrom)
			continue;
		const float target = st.phase == MoverPhase::ToTo ? m.to : m.from;
		const float step = m.speed * seconds;
		const float height = std::abs(target - st.height) <= step ? target
																  : st.height + (target > st.height ? step : -step);
		if (squeezes(i, height, body)) {
			st.phase = st.phase == MoverPhase::ToTo ? MoverPhase::ToFrom : MoverPhase::ToTo;
			continue;
		}
		const bool riding = m.part == MoverPart::Floor && body.grounded && body.sector == static_cast<int>(sectorOf[i]);
		setHeight(i, height);
		if (riding)
			body.feet = map.sectors[sectorOf[i]].floorAt(body.x, body.z);
		out.moved = true;
		if (height == target) {
			out.arrived = true;
			st.phase = st.phase == MoverPhase::ToTo ? MoverPhase::AtTo : MoverPhase::AtFrom;
			st.waited = 0.f;
		}
	}
	return out;
}
