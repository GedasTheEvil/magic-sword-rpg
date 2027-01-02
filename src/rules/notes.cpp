#include "notes.h"
#include "knowledge.h"
#include "../world/item_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <vector>

namespace {

constexpr size_t TOWN_DOORS = 6; // fewer houses are no town
constexpr float MIDDLE = 0.25f, OUTSIDE = 2.f; // of the town's reach: nearer is its middle, farther is out of it

float median(std::vector<float> values) {
	const auto mid = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
	std::ranges::nth_element(values, mid);
	return *mid;
}

} // namespace

bool readsNotes(const Party& party) { return knows(party, "letters"); }

void noteMix(const Tables& tables, Party& party, std::string_view a, std::string_view b) {
	if (const AlchemyRow* row = tables.mix(a, b))
		party.notes.mixes.emplace(row->input1, row->input2);
}

void noteTrainer(Party& party, const NpcRow& who, const Talk& talk, const TrainerNote& place) {
	if (!talk.ranks.empty())
		party.notes.trainers[who.id] = place;
}

TrainerNote townPlace(const Region& region, const std::string& title, float x, float z) {
	std::vector<float> xs, zs;
	for (const RegionDoor& d : region.text.doors)
		if (!d.screen.empty()) { // a house; a cave's mouth is no part of the town
			xs.push_back(d.x);
			zs.push_back(d.z);
		}
	if (xs.size() < TOWN_DOORS)
		return {title, TownPart::None};
	const float midX = median(xs), midZ = median(zs);
	std::vector<float> distances;
	distances.reserve(xs.size());
	for (size_t i = 0; i < xs.size(); i++)
		distances.push_back(std::hypot(xs[i] - midX, zs[i] - midZ));
	const float reach = median(std::move(distances)), away = std::hypot(x - midX, z - midZ);
	if (away <= reach * MIDDLE)
		return {title, TownPart::Middle};
	// Clockwise from north (z grows south), an eighth each.
	const float turn = std::atan2(x - midX, midZ - z) / (2.f * std::numbers::pi_v<float>);
	const int eighth = (static_cast<int>(std::lround(turn * 8.f)) + 8) % 8;
	const TownPart first = away > reach * OUTSIDE ? TownPart::OffNorth : TownPart::North;
	return {title, static_cast<TownPart>(static_cast<int>(first) + eighth)};
}

std::string placeText(const TrainerNote& place) {
	constexpr std::array<const char*, 8> PART =
		{"northern", "north-east", "eastern", "south-east", "southern", "south-west", "western", "north-west"};
	constexpr std::array<const char*, 8> WAY =
		{"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
	if (place.part == TownPart::None)
		return "in " + place.region;
	if (place.part == TownPart::Middle)
		return "in the middle of " + place.region;
	if (place.part >= TownPart::OffNorth)
		return std::format(
			"{} of {}",
			WAY[static_cast<size_t>(place.part) - static_cast<size_t>(TownPart::OffNorth)],
			place.region
		);
	return std::format(
		"in {} {}",
		PART[static_cast<size_t>(place.part) - static_cast<size_t>(TownPart::North)],
		place.region
	);
}
