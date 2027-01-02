#include "world_update.h"
#include "bounties.h"
#include "afflictions.h"
#include "weapon_oils.h"
#include "character_stats.h"
#include "combat.h"
#include "hirelings.h"
#include "quests.h"
#include "reputation.h"
#include "rest.h"
#include "../world/body.h"
#include "../world/links.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>

DownStep updateDown(GameState& g, bool down, float seconds) {
	DownStep step;
	if (down && g.downFor < 0.f) {
		g.downFor = 0.f;
		step.fell = true;
	}
	if (g.downFor >= 0.f) {
		g.downFor += seconds;
		if (g.downFor >= DOWN_FADE_SECONDS) {
			wakeParty(g.party);
			g.downFor = -1.f;
			g.waking = true;
			step.woke = true;
		}
	}
	return step;
}

namespace {
constexpr float METRE_SLACK = 0.001f; // a 6 m edge measured as 5.9999 is 6
}

int fallPercent(float metres) {
	if (metres < BodyTuning::FALL_DAMAGE_FROM - METRE_SLACK)
		return 0;
	return std::min(100, 10 * (static_cast<int>(metres + METRE_SLACK) - 5));
}

int fallDamage(float metres, int healthMax) { return (healthMax * fallPercent(metres) + 99) / 100; }

std::string hurtByFall(Party& party, float metres, bool water) {
	const int percent = fallPercent(metres) / (water ? 2 : 1);
	if (percent == 0 || partyBuff(party, SpellEffect::FeatherFall) != nullptr)
		return {};
	for (Character& c : party.members) {
		if (c.conditions.test(static_cast<size_t>(Condition::Dead)) ||
			c.conditions.test(static_cast<size_t>(Condition::Stoned)))
			continue;
		const int damage = fallDamage(metres, c.healthMax) / (water ? 2 : 1);
		// Down to unconscious, never dead: dead is at minus endurance.
		loseHealth(c, std::min(damage, c.health - (1 - c.attribute(Attribute::Endurance))));
	}
	return std::format(
		"The party fell {} m{}: {} % of their health",
		static_cast<int>(metres + METRE_SLACK),
		water ? " into water" : "",
		percent
	);
}

std::vector<std::string>
questGoalsMet(const Tables& tables, const PartyTables& partyTables, GameState& g, const Cleared& cleared) {
	std::vector<std::string> said;
	for (const QuestRow* q : markKills(partyTables, g.party, mapName(g.mapDir), cleared))
		if (questStep(g.party, *q) == QuestStep::Ready)
			if (const NpcRow* giver = tables.npc(questHolder(g.party, *q));
				giver != nullptr && !follows(g.party, giver->id)) // one who is there says so (followerQuest, camp.h)
				said.push_back(std::format("Quest goal met: back to {}", giver->name));
	return said;
}

std::vector<std::string> followBounties(const Tables& tables, GameState& g) {
	std::vector<std::string> said;
	const std::string here = mapName(g.mapDir);
	const auto it = g.party.bounties.regions.find(here);
	Bounty* const bounty = it == g.party.bounties.regions.end() ? nullptr : &it->second;
	const Monster* monster = bounty != nullptr && bounty->step == BountyStep::Taken ? g.fight.bounty(bountyKey(*bounty))
																					: nullptr;
	if (monster != nullptr && !monster->alive()) {
		bounty->step = BountyStep::Killed;
		said.push_back(std::format("The bounty is earned: {} gold to fetch", bountyGold(*monster->row)));
		monster = nullptr;
	}
	const Body& body = g.cam.body;
	const bool stays = monster != nullptr &&
					   (onParty(*monster) || std::hypot(monster->x - body.x, monster->z - body.z) <= BOUNTY_SEEN);
	for (const std::string& region : lapseBounties(g.party, g.time.day(), stays ? here : ""))
		if (region == here) {
			g.fight.removeBounty(bountyKey(*bounty));
			const MonsterRow* row = tables.monster(bounty->monster);
			said.push_back(std::format("{}: the bounty has moved on", row != nullptr ? row->name : bounty->monster));
		}
	return said;
}

const Bounty* bountyToPlace(const GameState& g) {
	const std::string here = mapName(g.mapDir);
	const Bounty* bounty = bountyOf(g.party, here);
	if (bounty == nullptr || bounty->step == BountyStep::Offered || bounty->step == BountyStep::Lapsed)
		return nullptr;
	const std::string key = bountyKey(*bounty);
	if (g.fight.bounty(key) != nullptr)
		return nullptr;
	if (bounty->step == BountyStep::Taken)
		return bounty;
	const auto map = g.maps.find(here);
	return map != g.maps.end() && map->second.kills.contains(key) ? bounty : nullptr;
}

void clearOldBounties(const Party& party, const std::string& region, MapState& state) {
	const Bounty* bounty = bountyOf(party, region);
	const std::string now = bounty != nullptr ? bountyKey(*bounty) : "";
	const auto old = [&](const auto& entry) { return entry.first.starts_with(BOUNTY_KEY) && entry.first != now; };
	std::erase_if(state.kills, old);
	std::erase_if(state.wasting, old);
}

std::vector<std::string> endBuffs(const Tables& tables, GameState& g) {
	std::vector<std::string> said;
	std::string tired = tireHasted(g.party, g.time.minutes); // plan magic-expert-effects
	for (const std::string& id : expireBuffs(g.party, g.time.minutes))
		if (const std::string name = buffName(tables, Buff{.spell = id}); !name.empty())
			said.push_back(name + " ends");
	if (!tired.empty())
		said.push_back(std::move(tired));
	for (std::string& line : expireCoats(tables, g.party, g.time.minutes)) // plan weapon-oils
		said.push_back(std::move(line));
	return said;
}

std::vector<std::string> sacredHunt(const Tables& tables, GameState& g, const RegionText& region) {
	std::vector<std::string> said;
	for (const FightState::Prey& p : g.fight.takePrey())
		if (sacredForestAt(region, p.x, p.z) != nullptr)
			if (std::string text = changeReputation(tables, g.party, BALTIC, REPUTATION_SACRED); !text.empty())
				said.push_back("A kill in a sacred forest. " + text);
	return said;
}

void drainParty(const PartyTables& partyTables, GameState& g) {
	if (g.drainedTo >= 0.0) {
		drainConditions(partyTables, g.party, g.drainedTo, g.time.minutes);
		regenerate(g.party, g.drainedTo, g.time.minutes); // plan magic-expert-effects
	}
	stampDeaths(g.party, g.time.minutes); // plan magic-master-self
	g.drainedTo = g.time.minutes;
}

void passServiceTime(const PartyTables& partyTables, GameState& g, double minutes, bool rests) {
	g.time.minutes += minutes;
	drainParty(partyTables, g);
	if (rests)
		restOnTheWay(g.party);
}

void followMaxima(const Tables& tables, const PartyTables& partyTables, GameState& g) {
	applyHelp(partyTables, g.party); // plan hirelings
	for (Character& c : g.party.members)
		updateMaxima(tables, partyTables, c);
}

namespace {

// Can a party wading at (x, z) walk to ground out of the water within SPAN metres? No: the foot of a bank too steep to
// climb, deep water before it (plan water-walk). A flood over a grid of PACE metres.
bool leadsOut(const Ground& ground, const Region& region, float water, float x, float z) {
	constexpr float PACE = 0.5f, SPAN = 20.f;
	constexpr int HALF = static_cast<int>(SPAN / PACE), SIDE = 2 * HALF + 1;
	const auto index = [](int i, int j) { return static_cast<size_t>(j) * SIDE + static_cast<size_t>(i); };
	struct Spot {
		int i, j;
		float feet;
	};
	std::vector<char> seen(index(0, SIDE));
	std::vector<Spot> queue = {{HALF, HALF, region.heightAt(x, z)}};
	seen[index(HALF, HALF)] = 1;
	for (size_t next = 0; next < queue.size(); next++) {
		const Spot at = queue[next];
		if (water - at.feet <= BodyTuning::WATER_SINK)
			return true;
		for (const auto& [di, dj] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
			const int i = at.i + di, j = at.j + dj;
			if (i < 0 || j < 0 || i >= SIDE || j >= SIDE || seen[index(i, j)] != 0)
				continue;
			const float px = x + static_cast<float>(i - HALF) * PACE, pz = z + static_cast<float>(j - HALF) * PACE;
			if (!region.contains(px, pz))
				continue;
			if (const std::optional<Footing> under = ground.footing(px, pz, at.feet, BodyTuning::STEP)) {
				seen[index(i, j)] = 1;
				queue.push_back({i, j, under->floor});
			}
		}
	}
	return false;
}

// The ground nearest (x, z) that `ground` lets the party stand on, in rings a metre apart; none on the whole region.
std::optional<PlanPoint> nearestShore(const Ground& ground, const Region& region, float water, float x, float z) {
	const int far = static_cast<int>(std::hypot(region.sizeX(), region.sizeZ()));
	for (int ring = 0; ring < far; ring++) {
		const auto r = static_cast<float>(ring);
		const int spots = std::max(1, ring * 6);
		for (int i = 0; i < spots; i++) {
			const float a = 2.f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(spots);
			const PlanPoint p{x + r * std::cos(a), z + r * std::sin(a)};
			if (p.x < 0.f || p.z < 0.f || p.x > region.sizeX() || p.z > region.sizeZ())
				continue;
			const float height = region.heightAt(p.x, p.z);
			if (water - height <= BodyTuning::WADE_DEPTH && placeBody(ground, p.x, p.z, height) &&
				leadsOut(ground, region, water, p.x, p.z))
				return p;
		}
	}
	return std::nullopt;
}

} // namespace

WaterStep updateWater(GameState& g, const Region& region, const std::vector<Obstacle>& obstacles) {
	if (!region.text.water)
		return {};
	const float water = *region.text.water;
	Body& body = g.cam.body;
	const std::string map = mapName(g.mapDir);
	const float height = region.heightAt(body.x, body.z);
	const float depth = water - height;
	const Buff* walk = partyBuff(g.party, SpellEffect::WaterWalk);
	if (walk != nullptr && depth > BodyTuning::WATER_SINK) { // cast while wading: up onto the surface
		const float lift = water - BodyTuning::WATER_SINK - body.feet;
		if (lift > 0.f) {
			body.feet += lift;
			g.cam.eyeLag -= lift; // the eye follows smoothly
		}
	}
	const OutdoorGround plain(region);
	const ObstacleGround ground(plain, obstacles);
	const bool carried = depth > BodyTuning::WATER_SINK &&
						 std::abs(water - BodyTuning::WATER_SINK - body.feet) < 0.01f && body.feet - height > 0.05f;
	if (depth <= BodyTuning::WADE_DEPTH &&
		(!carried || walk != nullptr || leadsOut(ground, region, water, body.x, body.z))) {
		if (body.grounded && !carried && ground.footing(body.x, body.z, body.feet, BodyTuning::STEP))
			g.shore = GameState::Shore{map, body.x, body.z};
		return {};
	}
	if (walk != nullptr) {
		if (walk->until - g.time.minutes > WATER_WARNING || g.waterWarned == walk->until)
			return {};
		g.waterWarned = walk->until;
		return {false, "Water Walk is ending"};
	}
	if (!carried && ground.footing(body.x, body.z, body.feet, BodyTuning::STEP))
		return {}; // on something that stands in the water, or on its bed
	std::optional<PlanPoint> to;
	if (g.shore && g.shore->map == map &&
		placeBody(ground, g.shore->x, g.shore->z, region.heightAt(g.shore->x, g.shore->z)))
		to = PlanPoint{g.shore->x, g.shore->z};
	else
		to = nearestShore(ground, region, water, body.x, body.z);
	if (!to)
		return {};
	if (const std::optional<Body> placed = placeBody(ground, to->x, to->z, region.heightAt(to->x, to->z)))
		body = *placed;
	g.cam.eyeLag = 0.f;
	for (Character& c : g.party.members)
		if (c.health > 1)
			loseHealth(c, std::min(c.healthMax * WASHED_PERCENT / 100, c.health - 1));
	return {true, "The water carries the party back to the shore"};
}
