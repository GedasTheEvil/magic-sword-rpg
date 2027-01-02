#include "fruit_trees.h"
#include "../world/calendar.h"
#include "../world/decor_row.h"
#include "../world/item_row.h"
#include "../world/tables.h"
#include <cctype>
#include <cmath>
#include <format>
#include <numbers>
#include <string_view>
#include <utility>

namespace {

constexpr float HALF_DEG = 60.f; // in reach within this of the way the party looks, as a forage plant
// The tree for a click: its trunk up to where the crown begins, then the crown's width up to the top.
constexpr float TRUNK_CLICK = 0.5f, CROWN_FROM = 2.1f, CROWN_TO = 4.8f, CROWN_CLICK = 2.7f;
constexpr float CLICK_FAR = 40.f, CLICK_STEP = 0.1f; // metres along the ray

// "Apple" -> "an apple", "apples".
std::string lower(std::string name) {
	name.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(name.front())));
	return name;
}
std::string oneOf(const std::string& name) {
	const bool vowel = std::string_view("aeiou").contains(lower(name).front());
	return (vowel ? "an " : "a ") + lower(name);
}

} // namespace

FruitStand fruitStand(const FruitPicked& picked, int gameDay) {
	const Date today = dateOf(gameDay);
	const int date = today.month * 100 + today.day;
	if (date < FRUIT_FROM_MONTH * 100 + FRUIT_FROM_DAY || date > FRUIT_TO_MONTH * 100 + FRUIT_TO_DAY)
		return FruitStand::None;
	if (picked.year != today.year)
		return FruitStand::Ripe;
	if (picked.count >= FRUIT_A_YEAR)
		return FruitStand::Empty;
	return picked.day == gameDay ? FruitStand::Tomorrow : FruitStand::Ripe;
}

FruitPicked pickedOnce(const FruitPicked& picked, int gameDay) {
	const int year = dateOf(gameDay).year;
	return {year, picked.year == year ? picked.count + 1 : 1, gameDay};
}

std::vector<FruitTree> fruitTrees(const RegionText& text, const Tables& tables) {
	std::vector<FruitTree> out;
	for (const PlacedFruitTree& t : text.fruitTrees) {
		const ItemRow* item = tables.item(t.item);
		const DecorRow* tree = tables.decorRow(t.decor);
		const DecorRow* fruit = tree != nullptr ? tables.decorRow(tree->fruit) : nullptr;
		if (item != nullptr && fruit != nullptr)
			out.push_back({item, tree, fruit, t.x, t.z, t.yawDeg, 0.f, trunkRadius(*tree), t.key});
	}
	return out;
}

std::string fruitHint(const FruitTree& tree, FruitStand stand) {
	switch (stand) {
	case FruitStand::Ripe:
		return std::format("{}: Space to pick {}", tree.tree->name, oneOf(tree.item->name));
	case FruitStand::Tomorrow:
		return tree.tree->name + ": come back tomorrow";
	case FruitStand::Empty:
		return std::format("{}: no {}s left this year", tree.tree->name, lower(tree.item->name));
	case FruitStand::None:
		break;
	}
	return {};
}

void FruitTreeState::enter(const MapState& state, std::vector<FruitTree> trees) {
	picked_ = state.fruit;
	trees_ = std::move(trees);
}

FruitStand FruitTreeState::stand(size_t i, int gameDay) const {
	const auto picked = picked_.find(trees_[i].key);
	return fruitStand(picked != picked_.end() ? picked->second : FruitPicked{}, gameDay);
}

bool FruitTreeState::shows(size_t i, int gameDay) const {
	const FruitStand s = stand(i, gameDay);
	return s == FruitStand::Ripe || s == FruitStand::Tomorrow;
}

bool FruitTreeState::reaches(size_t i, float x, float z) const {
	const FruitTree& t = trees_[i];
	return std::hypot(t.x - x, t.z - z) - t.trunk <= FORAGE_REACH;
}

int FruitTreeState::inReach(float x, float z, float yawDeg, int gameDay) const {
	const float yaw = yawDeg * std::numbers::pi_v<float> / 180.f;
	const float aheadX = -std::sin(yaw), aheadZ = -std::cos(yaw);
	const float cosHalf = std::cos(HALF_DEG * std::numbers::pi_v<float> / 180.f);
	int best = -1;
	float bestD = 0.f;
	for (size_t i = 0; i < trees_.size(); i++) {
		const float dx = trees_[i].x - x, dz = trees_[i].z - z, d = std::hypot(dx, dz);
		if (!reaches(i, x, z) || (best >= 0 && d >= bestD) || dx * aheadX + dz * aheadZ < cosHalf * d ||
			stand(i, gameDay) == FruitStand::None)
			continue;
		best = static_cast<int>(i);
		bestD = d;
	}
	return best;
}

int FruitTreeState::under(const ViewRay& ray, int gameDay) const {
	const int steps = static_cast<int>(CLICK_FAR / CLICK_STEP);
	for (int k = 1; k <= steps; k++) {
		const float t = static_cast<float>(k) * CLICK_STEP;
		const float x = ray.x + ray.dx * t, y = ray.y + ray.dy * t, z = ray.z + ray.dz * t;
		for (size_t i = 0; i < trees_.size(); i++) {
			const FruitTree& tree = trees_[i];
			const float up = y - tree.y, off = std::hypot(x - tree.x, z - tree.z);
			if (up >= 0.f && up <= CROWN_TO && off <= (up < CROWN_FROM ? TRUNK_CLICK : CROWN_CLICK) &&
				stand(i, gameDay) != FruitStand::None)
				return static_cast<int>(i);
		}
	}
	return -1;
}

std::string
FruitTreeState::pick(size_t i, const Tables& tables, Party& party, int selected, ItemCells cells, int gameDay) {
	const FruitTree& tree = trees_[i];
	const FruitStand now = stand(i, gameDay);
	if (now != FruitStand::Ripe)
		return fruitHint(tree, now);
	const int member = putInGrids(tables, party, selected, *tree.item, cells);
	if (member < 0)
		return std::format("No room for the {}", tree.item->name);
	picked_[tree.key] = pickedOnce(picked_[tree.key], gameDay);
	return std::format("{} picks {}", party.members[static_cast<size_t>(member)].name, oneOf(tree.item->name));
}
