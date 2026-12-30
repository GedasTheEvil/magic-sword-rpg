#ifndef TRAPS_H
#define TRAPS_H

// Traps and secret doors (plan traps-secret-doors, design.md Maps, Traps and secret doors), GL-free: what the party
// perceives of them, disarming, a trap going off. No roll decides either skill: a power (identifyPower) against the
// thing's difficulty, 1 to 20. Perception is the party's best conscious one's and works by itself; disarming is the
// selected character's. What is seen and what is spent stays so in the map's state. tests/unit/traps_test.cpp.

#include "character.h"
#include "party_names.h"
#include "../core/rng.h"
#include "../world/indoor.h"
#include "../world/map_lines.h"
#include "../world/map_state.h"
#include "../world/movement.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace TrapTuning {
constexpr float SEE_CHEST = 4.f; // metres a chest's trap is perceived from...
constexpr float SEE_FLOOR = 5.f; // ...and a floor's or a secret door
constexpr float REACH = 2.f; // metres to a floor trap's middle: it is disarmed from there
} // namespace TrapTuning

// The party's: its best conscious member's (identifyPower of the skill); 0 for none.
[[nodiscard]] int perceptionPower(const Party& party);
[[nodiscard]] bool canDisarm(const Character& c, int difficulty);

// A trap goes off: its damage rolled for each it hits (`opener` alone, or all), through damageCharacter (the
// resistances), half for one whose own perception reaches the difficulty, never past unconscious; then its condition
// (inflict: less the resistance to it). What to say: "Poisoned needle: Darius loses 7; Darius is poisoned".
std::string springTrap(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	const TrapRow& trap,
	int difficulty,
	int opener,
	double minutes,
	Rng& rng
);

// The traps and secret doors of the map the party is on.
// What a use of a chest does: opens it (no armed trap, or no key: it stays shut and the trap waits), only tries to
// disarm its trap (the chest stays shut), or springs it and then opens the chest.
enum class ChestUse : std::uint8_t { Open, Disarm, Spring };

class TrapState {
  public:
	enum class Kind : std::uint8_t { Chest, Floor, Door };
	struct Thing {
		Kind kind = Kind::Chest;
		std::string key; // its stable key: "chest:nook", "floor:stones", "door:cell"
		const TrapRow* trap = nullptr; // a door has none
		int difficulty = 1;
		int index = 0; // the chest's number, the floor's sector, the door's mover
		float x = 0.f, y = 0.f, z = 0.f; // a chest's or a plate's middle on the floor, a door's face's
		float yawDeg = 0.f; // a door's face: which way its model is turned
	};
	// Whether the eye sees the point (ChestState::Sees).
	using Sees = std::function<bool(float x, float y, float z)>;

	// The party is on a map with these chests (their y the floor's) and, indoors, `map`: the ones seen, sprung or
	// disarmed there before stay so.
	void
	enter(const MapState& state, const std::vector<PlacedChest>& chests, const IndoorMap* map, const Tables& tables);
	void store(MapState& state) const { state.traps = marks_; }
	// Every trap, and every face of every secret door.
	[[nodiscard]] const std::vector<Thing>& all() const { return things_; }
	[[nodiscard]] bool seen(size_t i) const { return mark(i).seen; }
	[[nodiscard]] bool spent(size_t i) const { return mark(i).spent; } // sprung, disarmed; a door: opened
	[[nodiscard]] int armed() const; // the traps not spent
	[[nodiscard]] int found() const; // the traps and secret doors seen
	// It is no trap any more, and everybody knows of it.
	void spend(size_t i) { marks_[things_[i].key] = {true, true}; }

	// What the party perceives from here, now seen: its numbers.
	std::vector<size_t> perceive(const Party& party, const Body& body, const Sees& sees);
	// The armed trap of chest `chest`; -1: none.
	[[nodiscard]] int ofChest(int chest) const;
	// A use of chest `chest`: a seen trap is disarmed first, an unseen or a forced (Shift) one springs.
	[[nodiscard]] ChestUse chestUse(int chest, bool unlocked, bool force) const;
	// The armed floor trap the party stands on; -1: none.
	[[nodiscard]] int underfoot(const Body& body) const;
	// The nearest armed floor trap already seen, within REACH in front of the party; -1: none.
	[[nodiscard]] int inReach(const Body& body, float yawDeg) const;
	// A face of secret door mover `mover` the party has seen; -1: none.
	[[nodiscard]] int seenDoor(int mover) const;
	// Secret door mover `mover` was opened: its line is no longer drawn.
	void openedDoor(int mover);
	// A seen trap's or a door's words on the message line: "Chest: a poisoned needle in the lock (Space to disarm)",
	// "A stone plate, falling stones: Space to disarm", "A hollow wall: Space to open".
	[[nodiscard]] std::string hint(size_t i) const;
	// "Darius disarms the poisoned needle".
	[[nodiscard]] std::string disarmText(size_t i, const Character& by) const;

  private:
	std::vector<Thing> things_;
	std::map<std::string, TrapMark> marks_; // the map's, by key
	[[nodiscard]] TrapMark mark(size_t i) const;
};

#endif
