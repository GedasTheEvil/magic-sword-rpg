// The things in reach (plan reach-targets, src/game/reach.h): the order of their kinds, whose hint is read when several
// come near at once, and when a hint is said.
#include "../../external/doctest/doctest.h"
#include "../../src/game/reach.h"
#include <algorithm>
#include <array>
#include <cstddef>

TEST_CASE("reach: the use key asks a corpse first, a switch last") {
	constexpr std::array ORDER = {
		ReachKind::Corpse,
		ReachKind::Villager,
		ReachKind::Door,
		ReachKind::Chest,
		ReachKind::Trap,
		ReachKind::Plant,
		ReachKind::FruitTree,
		ReachKind::Camp,
		ReachKind::Site,
		ReachKind::Switch,
	};
	for (size_t i = 0; i < ORDER.size(); i++)
		CHECK(static_cast<size_t>(ORDER[i]) == i);
}

TEST_CASE("reach: the hint said last is read: a trap's over a chest's over a plant's over a door's over a switch's") {
	constexpr std::array ORDER = {
		ReachKind::Switch,
		ReachKind::Door,
		ReachKind::FruitTree,
		ReachKind::Plant,
		ReachKind::Chest,
		ReachKind::Trap,
		ReachKind::SecretDoor,
		ReachKind::Camp,
		ReachKind::Site,
	};
	CHECK(std::ranges::equal(HINT_ORDER, ORDER));
}

TEST_CASE("reach: a hint is said once as its thing comes near, again after none was") {
	for (const ReachKind kind : HINT_ORDER) {
		NearThings near;
		CHECK_FALSE(near.comes(kind, -1));
		CHECK(near.comes(kind, 0));
		CHECK_FALSE(near.comes(kind, 0));
		CHECK_FALSE(near.comes(kind, -1));
		CHECK(near.comes(kind, 0));
	}
}

TEST_CASE("reach: straight from one to another says the other's hint, but for a plant and a chest") {
	for (const ReachKind kind : HINT_ORDER) {
		NearThings near;
		near.comes(kind, 0);
		CHECK(near.comes(kind, 1) == (kind != ReachKind::Plant && kind != ReachKind::Chest));
		CHECK(near.of(kind) == 1);
	}
}

TEST_CASE("reach: coming to a map with a chest in reach says its hint, with one in reach on the map left too") {
	for (const ReachKind kind : {ReachKind::Chest, ReachKind::Door, ReachKind::Plant, ReachKind::Switch}) {
		NearThings near;
		CHECK(near.comes(kind, 0));
		near.enter();
		CHECK(near.comes(kind, 0));
	}
}
