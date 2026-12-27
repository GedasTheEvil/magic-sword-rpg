#include "forage.h"
#include "knowledge.h"
#include "../world/map_lines.h"
#include "../world/decor_row.h"
#include "../world/item_row.h"
#include "../world/tables.h"
#include <cmath>
#include <format>
#include <map>
#include <numbers>
#include <string>
#include <utility>

std::vector<ForageSpot> forageSpots(const RegionText& text, const Tables& tables) {
	std::vector<ForageSpot> out;
	std::map<std::string, int> ordinals;
	for (const PlacedForage& f : text.forage) {
		const std::string line = lineKey(ordinals, f.item, f.key);
		const ItemRow* item = tables.item(f.item);
		const DecorRow* plant = item != nullptr ? tables.decorRow(item->plant) : nullptr;
		if (plant == nullptr)
			continue;
		int i = 0;
		for (const auto& [x, z] : forageSpread(f)) {
			out.push_back(
				{item, plant, x, z, 0.f, static_cast<float>((f.line * 97 + i * 61) % 360), f.line, groupKey(line, i)}
			);
			i++;
		}
	}
	return out;
}

std::vector<ForageSpot> lyingSpots(const std::vector<LyingItem>& items, const Tables& tables) {
	std::vector<ForageSpot> out;
	std::map<std::string, int> ordinals;
	for (const LyingItem& i : items) {
		// Its own prefix: a forage line of the same item counts apart.
		const std::string key = lineKey(ordinals, "item-" + i.item, i.key);
		const ItemRow* item = tables.item(i.item);
		const DecorRow* model = item != nullptr ? tables.decorRow(item->lies) : nullptr;
		if (model != nullptr)
			out.push_back({item, model, i.x, i.z, i.y, i.yawDeg, i.line, key, true});
	}
	return out;
}

bool canForage(const Party& party) { return knows(party, FORAGING); }

std::string plantHint(const Party& party, const ForageSpot& spot) {
	if (spot.lying)
		return spot.item->name + ": Space to pick up";
	return spot.plant->name + (canForage(party) ? ": Space to pick" : ": nobody in the party knows how to pick it");
}

std::string pickText(const Party& party, const ForageSpot& spot, int member) {
	const ItemRow& item = *spot.item;
	if (member < 0 && !spot.lying && !canForage(party))
		return std::format("Nobody in the party knows how to forage the {}", item.name);
	if (member < 0)
		return std::format("No room for the {}", item.name);
	if (spot.lying)
		return std::format("{} picks up the {}", party.members[static_cast<size_t>(member)].name, item.name);
	return std::format("{} picks {}", party.members[static_cast<size_t>(member)].name, item.name);
}

void ForageState::enter(const MapState& state, std::vector<ForageSpot> spots) {
	picked_ = state.picked;
	spots_ = std::move(spots);
}

bool ForageState::picked(size_t i) const { return i < spots_.size() && picked_.contains(spots_[i].key); }

int ForageState::left() const {
	int n = 0;
	for (size_t i = 0; i < spots_.size(); i++)
		if (!spots_[i].lying && !picked(i))
			n++;
	return n;
}

bool ForageState::reaches(size_t i, float x, float z) const {
	const ForageSpot& s = spots_[i];
	return std::hypot(s.x - x, s.z - z) <= ForageTuning::REACH;
}

int ForageState::inReach(float x, float z, float yawDeg) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(ForageTuning::HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestD = ForageTuning::REACH;
	for (size_t i = 0; i < spots_.size(); i++) {
		const float dx = spots_[i].x - x, dz = spots_[i].z - z, d = std::hypot(dx, dz);
		if (picked(i) || d > bestD)
			continue;
		if (d <= ForageTuning::UNDERFOOT || dx * aheadX + dz * aheadZ >= cosHalf * d) {
			best = static_cast<int>(i);
			bestD = d;
		}
	}
	return best;
}

int ForageState::pick(size_t i, const Tables& tables, Party& party, int selected, ItemCells cells) {
	if (i >= spots_.size() || picked(i) || (!spots_[i].lying && !canForage(party)))
		return -1;
	const int member = putInGrids(tables, party, selected, *spots_[i].item, cells);
	if (member >= 0)
		picked_.insert(spots_[i].key);
	return member;
}
