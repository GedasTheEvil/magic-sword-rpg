// The hunts (plan wolves-hunt-deer, design.md, Wolves): a pack runs at a deer, the herd flees, all of it only while the
// party looks on, so that nothing dies unseen. A hunt is an enmity with conditions; the chase, the blows and the flight
// are monsters.cpp's.
#include "monsters.h"
#include "monster_row.h"
#include <algorithm>
#include <cmath>

using namespace MonsterTuning;

namespace {

bool calm(const Monster& m) {
	return !calmed(m) && !flees(m) &&
		   (m.state == MonsterState::Idle || m.state == MonsterState::Wander || m.state == MonsterState::Home);
}

// Whether the party could see it, whichever way it looks: near enough, a clear line from its eye.
bool partySees(const MonsterGround& world, const PartySpot& party, const Monster& m) {
	const Spot at = spotOf(m);
	return std::hypot(at.x - party.x, at.z - party.z) <= HUNT_SEEN &&
		   world.clear(party.x, party.eye, party.z, at.x, at.eye, at.z);
}

} // namespace

bool Monsters::startHunt(const MonsterGround& world, int i, const PartySpot& party, Rng& rng) {
	const Monster& m = all[static_cast<size_t>(i)];
	int prey = THE_PARTY;
	float nearest = m.row->sight;
	for (size_t k = 0; k < all.size(); k++) {
		const Monster& o = all[k];
		if (!o.alive() || !std::ranges::contains(m.row->hunts, o.row->family))
			continue;
		const Spot at = spotOf(o);
		if (const float d = distanceTo(at, i); d < nearest && sees(world, i, at.x, at.eye, at.z)) {
			prey = static_cast<int>(k);
			nearest = d;
		}
	}
	if (prey == THE_PARTY || !partySees(world, party, m) || !partySees(world, party, all[static_cast<size_t>(prey)]))
		return false;
	const float bolt = rng.percent(HUNT_LATE) ? 0.f : HUNT_BOLT;
	const std::string& family = all[static_cast<size_t>(prey)].row->family;
	const float x = m.x, z = m.z;
	for (Monster& o : all) {
		if (o.row->family != m.row->family || !calm(o) || o.fightsFor > 0.f || o.hunt.rest > 0.f ||
			std::hypot(o.x - x, o.z - z) > PACK_CALL || !std::ranges::contains(o.row->hunts, family))
			continue;
		turnAt(o, prey, true);
		if (o.state == MonsterState::Chase) // not one that runs from its wounds
			o.hunt = {.left = HUNT_SECONDS, .rest = HUNT_REST, .unseen = 0.f, .bolt = bolt};
	}
	return true;
}

void Monsters::followHunt(
	const MonsterGround& world,
	int i,
	const PartySpot& party,
	float seconds,
	std::vector<MonsterEvent>& events
) {
	Monster& m = all[static_cast<size_t>(i)];
	if (m.hostile && !party.unseen && distanceTo(party, i) <= HUNT_PARTY &&
		sees(world, i, party.x, party.eye, party.z)) {
		m.hunt.left = 0.f;
		turnOn(m);
		m.forgetWay();
		events.push_back({MonsterEvent::Kind::Noticed, i});
		return;
	}
	Monster& prey = all[static_cast<size_t>(m.foe)];
	m.hunt.left -= seconds;
	m.hunt.unseen = partySees(world, party, m) || partySees(world, party, prey) ? 0.f : m.hunt.unseen + seconds;
	const bool seen = std::ranges::any_of(all, [&](const Monster& o) { // by one of the pack: the rest follow it
		return o.alive() && hunting(o) && o.foe == m.foe && o.lost <= HUNT_LOST;
	});
	if (!hunting(m) || m.hunt.unseen > HUNT_UNSEEN || !seen) {
		m.hunt.left = 0.f;
		dropFoe(m);
		return;
	}
	if (calm(prey) && distanceTo(spotOf(prey), i) <= m.hunt.bolt) {
		turnAt(prey, i, false);
		callHerd(prey, i);
	}
}
