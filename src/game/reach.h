#ifndef REACH_H
#define REACH_H

// The things the party uses (plan reach-targets): one list of their kinds, walked by the use key, a click on the view,
// the right button's look and the hints on the message line (Exploration::use, clickView, lookAt, updateHints). A new
// kind is a ReachKind here and its row in reach.cpp. tests/unit/reach_test.cpp.

#include "../rules/fight_state.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

class Exploration;

// In the order the use key asks them: the first with one in reach is used.
enum class ReachKind : std::uint8_t {
	Corpse,
	Villager,
	Door, // to a building or another map
	Chest,
	Trap, // on the floor, seen
	Plant, // a lying item too
	FruitTree, // in its season (plan map-items)
	Camp, // a place to put a tent up (plan fort-steward)
	Site, // a place craftsmen can raise a building on (plan fort-church)
	Switch, // the use key asks every mover then (UseMover)
	SecretDoor, // a mover: only its hint is its own
	SpellMark, // never used, struck by a spell: no row in the list, only its number in NearThings (updateMarks)
};
constexpr size_t REACH_TARGETS = static_cast<size_t>(ReachKind::SpellMark); // the kinds with a row
constexpr size_t REACH_KINDS = REACH_TARGETS + 1;

// The order the hints are said in, which is not the use key's: the message line keeps the last one said, so of two that
// come in reach in the same frame the later kind here is read.
constexpr std::array HINT_ORDER = {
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

// The number of the thing of each kind that is near; -1: none. Its hint is said as it comes near.
class NearThings {
  public:
	NearThings() { near_.fill(-1); }
	[[nodiscard]] int of(ReachKind kind) const { return near_[static_cast<size_t>(kind)]; }
	void set(ReachKind kind, int thing) { near_[static_cast<size_t>(kind)] = thing; }
	// `thing` is the one in reach now: whether to say its hint. From one straight to another says the other's, but not
	// for plants and chests: those say one only after none was in reach.
	bool comes(ReachKind kind, int thing) {
		const int was = of(kind);
		set(kind, thing);
		const bool onlyAfterNone = kind == ReachKind::Plant || kind == ReachKind::Chest;
		return thing >= 0 && (onlyAfterNone ? was < 0 : was != thing);
	}
	// The party enters a map: nothing near yet. A floor trap's and a secret door's number stay, as they always have.
	void enter() {
		for (size_t i = 0; i < REACH_KINDS; i++)
			if (const auto kind = static_cast<ReachKind>(i); kind != ReachKind::Trap && kind != ReachKind::SecretDoor)
				set(kind, -1);
	}

  private:
	std::array<int, REACH_KINDS> near_{};
};

// What the right button's look finds along a ray.
struct ReachLook {
	float distance = 0.f;
	std::string name;
};

// What a kind says of its things, by their numbers. A null function: the kind has no such thing.
struct ReachTarget {
	ReachKind kind;
	int (*inReach)(const Exploration& e); // the one the use key takes; -1: none
	void (*use)(Exploration& e, int thing) = nullptr;
	// A click: the one under the ray (-1: none), whether it is close enough to use (null: `use` says so itself) and
	// what to say when it is not.
	int (*under)(const Exploration& e, const ViewRay& ray) = nullptr;
	bool (*reaches)(const Exploration& e, int thing) = nullptr;
	std::string (*tooFar)(const Exploration& e, int thing) = nullptr;
	// The one along the ray that wins over what was found `nearest` metres along it.
	std::optional<ReachLook> (*look)(const Exploration& e, const ViewRay& ray, float nearest) = nullptr;
	// Each frame before its hint: what the kind shows and does by itself.
	void (*refresh)(Exploration& e) = nullptr;
	std::string (*hint)(const Exploration& e, int thing) = nullptr; // empty: nothing to say
};

#endif
