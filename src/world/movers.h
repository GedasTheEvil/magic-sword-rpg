#ifndef MOVERS_H
#define MOVERS_H

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include "indoor.h"
#include "links.h"
#include "movement.h"

// Moving doors and lifts (plan map-movers, design.md Maps, Moving parts): an indoor map's `mover` lines move their
// sector's floor or ceiling, the `switch` lines trigger them. GL-free: the movers change the map's sector heights in
// place, so the ground (IndoorGround), the mesh's moving part (indoor_mesh.h) and the tests read them as they stand.
//
// A trigger sends a mover to its other end (at FROM or on its way back: to TO; else back to FROM); a mover with
// `return` comes back by itself after its seconds at TO. The party rides a floor it stands on; a surface that would
// squeeze the party (a door closing on it, a lift lifting it into a ceiling) turns back instead.

enum class MoverPhase : std::uint8_t { AtFrom, ToTo, AtTo, ToFrom };

struct MoverState {
	float height = 0.f; // the surface's height at its sector's first point
	MoverPhase phase = MoverPhase::AtFrom;
	float waited = 0.f; // at TO with `return`: the seconds so far
};

// A mover's stable key (plan game-state-complete): its sector and part ("gate:ceil"), one mover each (checkIndoor).
[[nodiscard]] std::string moverKey(const IndoorMover& mover);
using MoverStates = std::map<std::string, MoverState>; // by moverKey (MapState::movers)

// Whether some member carries the item (its id), for the keys.
using Carries = std::function<bool(std::string_view item)>;

// What a trigger did: the mover set off (or turned), or it is locked and the party lacks its key.
struct Triggered {
	enum class Result : std::uint8_t { None, Moved, Locked } result = Result::None;
	std::string key; // Moved or Locked: the mover's key item (empty: it has none)
	bool opening = false; // Moved: on its way to TO
};

// A mover's faces (the walls of the sectors its sector joins, used from their side), where a `use` mover is triggered
// (plan map-movers; the map checker's reach too, plan map-check).
std::vector<DoorSpot> moverFaces(const IndoorMap& map, size_t mover);

class MapMovers {
  public:
	// The movers of `map` (a checked one) at FROM: the map's sectors set so. The map stays where it is.
	explicit MapMovers(IndoorMap& map);

	// The use key: the switch or `use` mover face in reach (doorInReach's rules), else the `use` mover the party stands
	// in. None when there is neither.
	Triggered use(const Body& body, float yawDeg, const Carries& carries);
	// The switch in reach (an index into map.switches); -1 for none (its hint on the message line).
	[[nodiscard]] int switchInReach(const Body& body, float yawDeg) const;
	// The shut secret door whose face the use key would open (plan traps-secret-doors); -1 for none.
	[[nodiscard]] int secretInReach(const Body& body, float yawDeg) const;
	// The doors of these sectors opened for good (plan fire-proving-grounds, a map's spell marks): sent to TO, whatever
	// they do; nothing for one there.
	void open(const std::vector<std::string>& sectors);
	// Mover i triggered, its key checked.
	Triggered trigger(size_t i, const Carries& carries);

	// What one update did.
	struct Update {
		bool moved = false; // some surface moved: the mesh's moving part is stale
		bool arrived = false; // some mover came to its end: the monsters' ways are stale
		Triggered stepped; // a `step` mover the party stepped onto
	};
	// One update of `seconds`: the step triggers (the party entered a sector), the motion, the party riding a floor
	// and never squeezed.
	Update update(Body& body, float seconds, const Carries& carries);

	[[nodiscard]] const std::vector<MoverState>& states() const { return states_; }
	// The movers where they stood when the party left the map (plan game-state-complete): each one in `saved` set so,
	// its height kept between its ends; the others at FROM.
	void restore(const MoverStates& saved);
	// Where each mover stands, by moverKey: written into the map's state on leaving it.
	[[nodiscard]] MoverStates store() const;

  private:
	IndoorMap& map;
	std::vector<size_t> sectorOf; // by mover: its sector's index
	std::vector<MoverState> states_;
	// What the use key reaches: the switches, then the `use` movers' faces; what each does.
	std::vector<DoorSpot> spots;
	struct SpotAction {
		int switchIndex = -1; // a switch, or...
		size_t mover = 0; // ...this mover's face
	};
	std::vector<SpotAction> actions;
	int lastSector = -2; // the sector the party stood on in the last update (-2: none yet)

	void setHeight(size_t i, float height);
	[[nodiscard]] bool squeezes(size_t i, float height, const Body& body) const;
};

#endif
