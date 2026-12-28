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

std::optional<Item> chestItem(const Tables& tables, const ChestItem& left) {
	std::string error;
	std::optional<Item> item = parseItem(tables, left.key, error);
	if (item && left.known)
		item->identified = true;
	return item;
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
	return opened(i) ? "Chest: Space to open, something is left in it" : "Chest: Space to open";
}

ChestState::Opened ChestState::open(size_t i, const ChestOpener& by) {
	const PlacedChest& chest = chests_[i];
	Opened out;
	if (!opened(i)) {
		if (!unlocked(i, by.party)) {
			const ItemRow* key = by.tables.item(chest.key);
			out.text = std::format("Locked: it takes the {}", key != nullptr ? key->name : chest.key);
			return out;
		}
		out.opened = true;
		ChestLeft& left = opened_[chest.id];
		left.gold = chestGold(chest, by.rng);
		for (std::string& key : chestItems(by.tables, chest, by.rng))
			left.items.push_back({std::move(key)});
	}
	ChestLeft& left = opened_[chest.id];
	// A save's, no longer in the tables.
	std::erase_if(left.items, [&](const ChestItem& item) { return !chestItem(by.tables, item); });
	out.inside = !left.empty();
	if (!out.inside)
		out.text = "The chest is empty";
	return out;
}

ChestTaken ChestState::takeGold(size_t i, const ChestOpener& by) {
	const int found = std::exchange(opened_.at(chests_[i].id).gold, 0);
	if (found <= 0)
		return {};
	const int cut = hirelingsCut(by.partyTables, by.party, found);
	by.party.gold += found - cut;
	ChestTaken out{.text = std::format("{} gold", found), .gold = true};
	if (cut > 0)
		out.text += std::format(", {} of it to the hired help", cut);
	return out;
}

ChestTaken ChestState::take(size_t i, const Item& item, const ChestOpener& by, int member) {
	std::vector<ChestItem>& items = opened_.at(chests_[i].id).items;
	const auto it = std::ranges::find_if(items, [&](const ChestItem& c) { return chestItem(by.tables, c) == item; });
	if (it == items.end())
		return {};
	const std::string name = itemName(by.tables, item);
	const ItemCells cells = by.cells(*by.tables.item(item.id));
	int who = member;
	if (member < 0)
		who = putInGrids(by.party, by.selected, item, cells);
	else {
		InventoryGrid& pack = by.party.members[static_cast<size_t>(member)].inventory;
		if (const auto at = pack.freeCell(cells))
			pack.place(item, at->first, at->second, cells);
		else
			who = -1;
	}
	if (who < 0)
		return {
			.text = member < 0 ? std::format("No room for the {}", name)
							   : std::format(
									 "No room in {}'s pack for the {}",
									 by.party.members[static_cast<size_t>(member)].name,
									 name
								 ),
			.noRoom = true
		};
	items.erase(it);
	return {
		.text = std::format("{} takes the {}", by.party.members[static_cast<size_t>(who)].name, name),
		.item = true
	};
}

ChestTaken ChestState::takeAll(size_t i, const ChestOpener& by) {
	ChestTaken out = takeGold(i, by);
	std::vector<std::vector<std::string>> taken(by.party.members.size()); // names, by who took them
	std::vector<std::string> noRoom;
	std::vector<ChestItem>& items = opened_.at(chests_[i].id).items;
	std::vector<ChestItem> stay;
	for (const ChestItem& left : items) {
		const std::optional<Item> item = chestItem(by.tables, left);
		if (!item)
			continue;
		const int who = putInGrids(by.party, by.selected, *item, by.cells(*by.tables.item(item->id)));
		(who < 0 ? noRoom : taken[static_cast<size_t>(who)]).push_back(itemName(by.tables, *item));
		if (who < 0)
			stay.push_back(left);
	}
	items = std::move(stay);
	const auto add = [&](const std::string& part) { out.text += (out.text.empty() ? "" : "; ") + part; };
	for (size_t m = 0; m < taken.size(); m++)
		if (!taken[m].empty()) {
			add(std::format("{} takes the {}", by.party.members[m].name, joined(taken[m])));
			out.item = true;
		}
	if (!noRoom.empty()) {
		add(std::format("no room for the {}", joined(noRoom)));
		out.noRoom = true;
	}
	if (out.text.starts_with("no room"))
		out.text.front() = 'N';
	return out;
}

void ChestState::know(size_t i, const Tables& tables, const Item& unknown) {
	for (ChestItem& left : opened_.at(chests_[i].id).items)
		if (chestItem(tables, left) == unknown) {
			left.known = true;
			return;
		}
}
