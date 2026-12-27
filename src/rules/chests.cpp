#include "chests.h"
#include "combat.h"
#include "hirelings.h"
#include "item.h"
#include "loot.h"
#include "../world/tsv.h"
#include "../world/decor_row.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace {
constexpr float HALF_DEG = 60.f; // in front: within this of the way the party looks
constexpr float STEP_APART = 1.5f; // metres its base may lie over or under the feet
constexpr float LOOK_AT = 0.45f; // metres over its base: what the eye must see of it

std::string joined(const std::vector<std::string>& names) {
	std::string out;
	for (size_t i = 0; i < names.size(); i++)
		out += (i == 0 ? "" : i + 1 == names.size() ? " and the " : ", the ") + names[i];
	return out;
}
} // namespace

int chestGold(const PlacedChest& chest, Rng& rng) {
	if (const std::optional<Dice> dice = chest.gold.empty() ? std::nullopt : parseDice(chest.gold))
		return std::max(0, rollDice(*dice, rng));
	Dice dice;
	dice.count = chest.level;
	dice.sides = CHEST_GOLD_SIDES;
	return rollDice(dice, rng) * CHEST_GOLD_TIMES;
}

std::vector<std::string> chestItems(const Tables& tables, const PlacedChest& chest, Rng& rng) {
	std::vector<std::string> out;
	for (int i = 0; i < chest.items; i++)
		if (std::string item = rollTreasure(tables, chest.level, rng); !item.empty())
			out.push_back(std::move(item));
	for (const std::string& id : chest.holds)
		if (const ItemRow* row = tables.item(id))
			out.push_back(itemKey(knownItem(*row)));
	return out;
}

void ChestState::enter(const MapState& state, std::vector<PlacedChest> chests, const Tables& tables) {
	chests_ = std::move(chests);
	opened_ = state.chests;
	boxes_.clear();
	const DecorRow* row = tables.decorRow(CHEST_SHUT);
	const CollisionBox box = row != nullptr && !row->box.boxes.empty() ? row->box.boxes.front() : CollisionBox{};
	for (const PlacedChest& c : chests_)
		boxes_.push_back({box, c.x, c.y, c.z, c.yawDeg, true, true});
}

int ChestState::left() const {
	int n = 0;
	for (size_t i = 0; i < chests_.size(); i++)
		n += opened(i) ? 0 : 1;
	return n;
}

bool ChestState::unlocked(size_t i, const Party& party) const {
	return opened(i) || chests_[i].key.empty() || carries(party, chests_[i].key);
}

bool ChestState::empty(size_t i) const {
	const auto it = opened_.find(chests_[i].id);
	return it != opened_.end() && it->second.empty();
}

bool ChestState::reaches(size_t i, const Body& body, const Sees& sees) const {
	const PlacedChest& c = chests_[i];
	return std::hypot(c.x - body.x, c.z - body.z) <= CHEST_REACH && std::abs(c.y - body.feet) <= STEP_APART &&
		   (!sees || sees(c.x, c.y + LOOK_AT, c.z));
}

int ChestState::inReach(const Body& body, float yawDeg, const Sees& sees) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestD = CHEST_REACH;
	for (size_t i = 0; i < chests_.size(); i++) {
		const float dx = chests_[i].x - body.x, dz = chests_[i].z - body.z, d = std::hypot(dx, dz);
		if (d > bestD || empty(i) || dx * aheadX + dz * aheadZ < cosHalf * d || !reaches(i, body, sees))
			continue;
		best = static_cast<int>(i);
		bestD = d;
	}
	return best;
}

std::optional<ChestState::Hit> ChestState::pick(const ViewRay& ray) const {
	std::optional<Hit> best;
	for (size_t i = 0; i < boxes_.size(); i++)
		if (const std::optional<float> t = boxes_[i].rayHit(ray.x, ray.y, ray.z, ray.dx, ray.dy, ray.dz);
			t && (!best || *t < best->distance))
			best = Hit{static_cast<int>(i), *t};
	return best;
}

std::string ChestState::hint(size_t i) const {
	return opened(i) ? "Chest: Space to take what is left in it" : "Chest: Space to open";
}

ChestState::Opened ChestState::open(size_t i, const ChestOpener& by) {
	const PlacedChest& chest = chests_[i];
	Opened out;
	std::string gold;
	if (!opened(i)) {
		if (!unlocked(i, by.party)) {
			const ItemRow* key = by.tables.item(chest.key);
			out.text = std::format("Locked: it takes the {}", key != nullptr ? key->name : chest.key);
			return out;
		}
		out.opened = true;
		const int found = chestGold(chest, by.rng);
		const int cut = hirelingsCut(by.partyTables, by.party, found);
		by.party.gold += found - cut;
		if (found > 0)
			gold = std::format("{} gold", found);
		if (cut > 0)
			gold += std::format(", {} of it to the hired help", cut);
		out.took = found > 0;
		opened_[chest.id] = chestItems(by.tables, chest, by.rng);
	}
	std::vector<std::string>& left = opened_[chest.id];
	std::vector<std::vector<std::string>> taken(by.party.members.size()); // names, by who took them
	std::vector<std::string> noRoom, stay;
	for (const std::string& key : left) {
		std::string error;
		const std::optional<Item> item = parseItem(by.tables, key, error);
		if (!item)
			continue; // a save's, no longer in the tables
		const int who = putInGrids(by.party, by.selected, *item, by.cells(*by.tables.item(item->id)));
		(who < 0 ? noRoom : taken[static_cast<size_t>(who)]).push_back(itemName(by.tables, *item));
		if (who < 0)
			stay.push_back(key);
	}
	left = std::move(stay);
	std::string text = gold;
	const auto add = [&](const std::string& part) { text += (text.empty() ? "" : "; ") + part; };
	for (size_t m = 0; m < taken.size(); m++)
		if (!taken[m].empty()) {
			add(std::format("{} takes the {}", by.party.members[m].name, joined(taken[m])));
			out.took = true;
		}
	if (!noRoom.empty())
		add(std::format("no room for the {}", joined(noRoom)));
	if (text.starts_with("no room"))
		text.front() = 'N';
	out.text = text.empty() ? "The chest is empty" : out.opened ? "The chest: " + text : text;
	return out;
}
