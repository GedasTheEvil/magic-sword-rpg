#include "traps.h"
#include "afflictions.h"
#include "combat.h"
#include "damage.h"
#include "../world/links.h"
#include "../world/movers.h"
#include "../world/rule_names.h"
#include "../world/trap_row.h"
#include "../world/monster_row.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace {
constexpr float HALF_DEG = 60.f; // in front: within this of the way the party looks
constexpr float STEP_APART = 1.5f; // metres its floor may lie over or under the feet
constexpr float OFF_WALL = 0.05f; // metres before a door's face: the point the eye must see

PlanPoint middleOf(const Sector& s) {
	PlanPoint sum;
	for (const PlanPoint& p : s.points)
		sum = {sum.x + p.x, sum.z + p.z};
	const auto n = static_cast<float>(s.points.size());
	return {sum.x / n, sum.z / n};
}

std::string lowered(std::string name) {
	if (!name.empty())
		name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
	return name;
}

bool isGone(const Character& c) {
	return c.conditions.test(static_cast<size_t>(Condition::Dead)) ||
		   c.conditions.test(static_cast<size_t>(Condition::Stoned));
}
} // namespace

int perceptionPower(const Party& party) {
	int best = 0;
	for (const Character& c : party.members)
		if (conscious(c))
			best = std::max(best, identifyPower(c.skill(Skill::Perception)));
	return best;
}

bool canDisarm(const Character& c, int difficulty) { return identifyPower(c.skill(Skill::DisarmTraps)) >= difficulty; }

std::string springTrap(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	const TrapRow& trap,
	int difficulty,
	int opener,
	double minutes,
	Rng& rng
) {
	std::string hurt, ill;
	for (int i = 0; i < PARTY_SIZE; i++) {
		Character& c = party.members[static_cast<size_t>(i)];
		if ((!trap.party && i != opener) || isGone(c))
			continue;
		int amount = rollDice(trap.damage, rng);
		if (conscious(c) && identifyPower(c.skill(Skill::Perception)) >= difficulty)
			amount /= 2;
		// Down to unconscious, never dead (dead is at minus endurance), as a fall.
		amount = std::clamp(amount, 0, std::max(0, c.health - (1 - c.attribute(Attribute::Endurance))));
		const int taken = damageCharacter(tables, c, trap.type, amount);
		hurt += hurt.empty() ? std::format("{} loses {}", c.name, taken) : std::format(", {} {}", c.name, taken);
		if (trap.condition)
			ill += inflict(tables, partyTables, c, {.condition = *trap.condition, .percent = 100}, minutes, rng);
	}
	return std::format("{}: {}{}", trap.name, hurt.empty() ? "nobody is hurt" : hurt, ill);
}

void TrapState::enter(
	const MapState& state,
	const std::vector<PlacedChest>& chests,
	const IndoorMap* map,
	const Tables& tables
) {
	marks_ = state.traps;
	things_.clear();
	for (size_t i = 0; i < chests.size(); i++) {
		const PlacedChest& c = chests[i];
		if (const TrapRow* row = tables.trap(c.trap))
			things_.push_back(
				{Kind::Chest, "chest:" + c.id, row, c.trapDifficulty, static_cast<int>(i), c.x, c.y, c.z, c.yawDeg}
			);
	}
	if (map == nullptr)
		return;
	for (const IndoorTrap& t : map->traps) {
		const TrapRow* row = tables.trap(t.trap);
		const int sector = map->sectorIndex(t.sector);
		if (row == nullptr || sector < 0)
			continue;
		const Sector& s = map->sectors[static_cast<size_t>(sector)];
		const PlanPoint middle = middleOf(s);
		things_.push_back(
			{Kind::Floor,
			 "floor:" + t.id,
			 row,
			 t.difficulty,
			 sector,
			 middle.x,
			 s.floorAt(middle.x, middle.z),
			 middle.z,
			 0.f}
		);
	}
	for (size_t i = 0; i < map->movers.size(); i++) {
		const IndoorMover& m = map->movers[i];
		if (!m.secret)
			continue;
		for (const DoorSpot& face : moverFaces(*map, i)) {
			const float dx = face.b.x - face.a.x, dz = face.b.z - face.a.z, len = std::hypot(dx, dz);
			// The model's front is to the south at yaw 0; the wall's is into the room, (-dz, dx).
			const float yaw = std::atan2(-dz / len, dx / len) * 180.f / std::numbers::pi_v<float>;
			things_.push_back(
				{Kind::Door,
				 "door:" + m.sector,
				 nullptr,
				 *m.secret,
				 static_cast<int>(i),
				 (face.a.x + face.b.x) / 2.f,
				 (face.low + face.high) / 2.f,
				 (face.a.z + face.b.z) / 2.f,
				 yaw}
			);
		}
	}
}

int TrapState::armed() const {
	int n = 0;
	for (size_t i = 0; i < things_.size(); i++)
		n += things_[i].kind != Kind::Door && !spent(i) ? 1 : 0;
	return n;
}

int TrapState::found() const {
	return static_cast<int>(std::ranges::count_if(marks_, [](const auto& m) { return m.second.seen; }));
}

TrapMark TrapState::mark(size_t i) const {
	const auto it = marks_.find(things_[i].key);
	return it == marks_.end() ? TrapMark{} : it->second;
}

std::vector<size_t> TrapState::perceive(const Party& party, const Body& body, const Sees& sees) {
	std::vector<size_t> fresh;
	const int power = perceptionPower(party);
	for (size_t i = 0; i < things_.size() && power > 0; i++) {
		const Thing& t = things_[i];
		if (seen(i) || spent(i) || t.difficulty > power)
			continue;
		const float range = t.kind == Kind::Chest ? TrapTuning::SEE_CHEST : TrapTuning::SEE_FLOOR;
		if (std::hypot(t.x - body.x, t.z - body.z) > range || std::abs(t.y - body.feet) > STEP_APART * 2.f)
			continue;
		float x = t.x, y = t.y + 0.1f, z = t.z;
		if (t.kind == Kind::Chest)
			y = t.y + 0.45f;
		else if (t.kind == Kind::Door) {
			const float yaw = t.yawDeg * std::numbers::pi_v<float> / 180.f;
			x += std::sin(yaw) * OFF_WALL;
			y = t.y + 1.f;
			z += std::cos(yaw) * OFF_WALL;
		}
		if (sees && !sees(x, y, z))
			continue;
		marks_[t.key].seen = true;
		fresh.push_back(i);
	}
	return fresh;
}

int TrapState::ofChest(int chest) const {
	for (size_t i = 0; i < things_.size(); i++)
		if (things_[i].kind == Kind::Chest && things_[i].index == chest && !spent(i))
			return static_cast<int>(i);
	return -1;
}

ChestUse TrapState::chestUse(int chest, bool unlocked, bool force) const {
	const int trap = ofChest(chest);
	if (trap < 0 || !unlocked)
		return ChestUse::Open;
	return seen(static_cast<size_t>(trap)) && !force ? ChestUse::Disarm : ChestUse::Spring;
}

int TrapState::underfoot(const Body& body) const {
	for (size_t i = 0; i < things_.size() && body.grounded; i++)
		if (things_[i].kind == Kind::Floor && things_[i].index == body.sector && !spent(i))
			return static_cast<int>(i);
	return -1;
}

int TrapState::inReach(const Body& body, float yawDeg) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestD = TrapTuning::REACH;
	for (size_t i = 0; i < things_.size(); i++) {
		const Thing& t = things_[i];
		if (t.kind != Kind::Floor || !seen(i) || spent(i) || std::abs(t.y - body.feet) > STEP_APART)
			continue;
		const float dx = t.x - body.x, dz = t.z - body.z, d = std::hypot(dx, dz);
		if (d > bestD || dx * aheadX + dz * aheadZ < cosHalf * d)
			continue;
		best = static_cast<int>(i);
		bestD = d;
	}
	return best;
}

int TrapState::seenDoor(int mover) const {
	for (size_t i = 0; i < things_.size(); i++)
		if (things_[i].kind == Kind::Door && things_[i].index == mover && seen(i))
			return static_cast<int>(i);
	return -1;
}

void TrapState::openedDoor(int mover) {
	for (size_t i = 0; i < things_.size(); i++)
		if (things_[i].kind == Kind::Door && things_[i].index == mover)
			spend(i);
}

std::string TrapState::hint(size_t i) const {
	const Thing& t = things_[i];
	switch (t.kind) {
	case Kind::Chest:
		return std::format("Chest: {} (Space to disarm)", t.trap->inChest);
	case Kind::Floor:
		return std::format("A loose stone plate, {}: Space to disarm", lowered(t.trap->name));
	case Kind::Door:
		break;
	}
	return "A hollow wall: Space to open";
}

std::string TrapState::disarmText(size_t i, const Character& by) const {
	return std::format("{} disarms the {}", by.name, lowered(things_[i].trap->name));
}
