#ifndef SPELL_MARKS_H
#define SPELL_MARKS_H

#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "collision.h"
#include "indoor.h"
#include "tables_fwd.h"

// An indoor map's spell marks (plan fire-proving-grounds, design.md Maps, Spell marks): things a spell's missile
// changes for good, dry roots a Fire Bolt burns away, a cold fire bowl it lights. Each stands as one decor until a
// missile of its spell hits it, then as another (or nothing); the doors its line `moves` open once every mark that
// names them is struck, and stay open. GL-free: the fight strikes them (FightState), the game shows them and opens the
// doors, the checker and the tests read them.
class SpellMarks {
  public:
	SpellMarks() = default;
	// The marks of `map` (a checked one), none struck. The map stays where it is.
	SpellMarks(const IndoorMap& map, const Tables& tables);

	struct Mark {
		const IndoorMark* line = nullptr;
		std::vector<Obstacle> before, after; // what blocks, unstruck and struck
		bool struck = false;
		// The middle of what a missile aims at, unstruck.
		float x = 0.f, y = 0.f, z = 0.f;
	};
	[[nodiscard]] const std::vector<Mark>& all() const { return marks_; }

	// Mark i struck; true when it was not before.
	bool strike(size_t i);
	// The marks struck since the last call, in order: the game shows them so.
	[[nodiscard]] std::vector<size_t> takeStruck();
	// The doors (sectors) that are open: every mark that names one is struck.
	[[nodiscard]] std::vector<std::string> open() const;

	// The unstruck mark whose box, grown by `slack` metres, holds the point; -1: none.
	[[nodiscard]] int at(float x, float y, float z, float slack) const;
	// The unstruck mark the ray hits first, within `range` metres; -1: none (a click).
	[[nodiscard]] int pick(float ox, float oy, float oz, float dx, float dy, float dz, float range) const;
	// Whether an unstruck mark stands between a and b (monsters and party see through none).
	[[nodiscard]] bool between(float ax, float ay, float az, float bx, float by, float bz) const;

	// What blocks now, added to `out`.
	void addObstacles(std::vector<Obstacle>& out) const;

	// The marks struck when the party left the map (plan game-state-complete), by their ids; and those to remember.
	void restore(const std::set<std::string>& struck);
	[[nodiscard]] std::set<std::string> store() const;

  private:
	std::vector<Mark> marks_;
	std::vector<size_t> fresh_; // struck, not taken yet
};

#endif
