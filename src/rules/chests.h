#ifndef CHESTS_H
#define CHESTS_H

// The treasure chests of a map (plan dungeon-chests, design.md Maps, Chests), GL-free: MM's. A `chest` line's
// (PlacedChest, map_lines.h) content is rolled as it is first opened; the party then takes what it wants of it (plan
// chest-screen: chest_screen.h), the rest stays in it, the gold too. Opened chests and what is left in them are kept in
// the map's state. tests/unit/chests_test.cpp.

#include "character.h"
#include "fight_state.h"
#include "inventory.h"
#include "../core/rng.h"
#include "../world/collision.h"
#include "../world/map_lines.h"
#include "../world/map_state.h"
#include "../world/tables_fwd.h"
#include "../world/monster_row.h"
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

// The decor rows a chest is drawn as; the shut one's box is both's.
constexpr const char* CHEST_SHUT = "chest_shut";
constexpr const char* CHEST_OPEN = "chest_open";

// The gold of a chest without its own dice: LEVEL d20 x 5.
constexpr int CHEST_GOLD_SIDES = 20, CHEST_GOLD_TIMES = 5;
[[nodiscard]] int chestGold(const PlacedChest& chest, Rng& rng);
// What a chest holds as it is first opened, as parseItem reads them: `items` rolled at its level, then its `holds`.
[[nodiscard]] std::vector<std::string> chestItems(const Tables& tables, const PlacedChest& chest, Rng& rng);

// An item left in a chest; none when the tables have it no more.
[[nodiscard]] std::optional<Item> chestItem(const Tables& tables, const ChestItem& left);

// Who opens it or takes from it, and with what: the party's tables and packs, the game's stream.
struct ChestOpener {
	const Tables& tables;
	const PartyTables& partyTables;
	Party& party;
	int selected = 0;
	Rng& rng;
	std::function<ItemCells(const ItemRow&)> cells; // an item's grid cells (itemCellsOf)
};

// What came out of a chest: the message line and what the game lets hear.
struct ChestTaken {
	std::string text;
	bool gold = false, item = false;
	bool noRoom = false; // something wanted stays in it
};

class ChestState {
  public:
	// Whether the eye sees the point (a wall between: no).
	using Sees = std::function<bool(float x, float y, float z)>;

	// The party is on a map with these chests (their y the floor's): the ones opened there before stay so.
	void enter(const MapState& state, std::vector<PlacedChest> chests, const Tables& tables);
	void store(MapState& state) const { state.chests = opened_; }
	[[nodiscard]] const std::vector<PlacedChest>& chests() const { return chests_; }
	[[nodiscard]] bool opened(size_t i) const { return opened_.contains(chests_[i].id); }
	[[nodiscard]] int left() const; // the ones never opened
	// Open, or without a key, or the party has it.
	[[nodiscard]] bool unlocked(size_t i, const Party& party) const;
	[[nodiscard]] bool empty(size_t i) const; // opened, nothing left in it
	// The nearest chest with something in it within CHEST_REACH, in front and in sight; -1: none.
	[[nodiscard]] int inReach(const Body& body, float yawDeg, const Sees& sees) const;
	// Whether chest i is close enough to open, whichever way the party looks (a click on it).
	[[nodiscard]] bool reaches(size_t i, const Body& body, const Sees& sees) const;
	// The chest the ray hits first, empty ones too, and how far along; none: no chest.
	struct Hit {
		int chest = 0;
		float distance = 0.f;
	};
	[[nodiscard]] std::optional<Hit> pick(const ViewRay& ray) const;
	// The message line as chest i comes in reach.
	[[nodiscard]] std::string hint(size_t i) const;
	// Opens chest i, its content rolled the first time. A `key` nobody carries: it stays shut.
	struct Opened {
		std::string text; // the message line: why there is nothing to see in it (locked, empty)
		bool opened = false; // its lid went up just now
		bool inside = false; // something is in it: its screen shows
	};
	Opened open(size_t i, const ChestOpener& by);
	// What is in an opened chest.
	[[nodiscard]] const ChestLeft& inside(size_t i) const { return opened_.at(chests_[i].id); }
	// All its gold into the purse, the hired help's share off it.
	ChestTaken takeGold(size_t i, const ChestOpener& by);
	// The item (one of its, as chestItem reads it) into the selected one's pack, else the next one's with room; into
	// `member`'s alone when given.
	ChestTaken take(size_t i, const Item& item, const ChestOpener& by, int member = -1);
	// The gold and every item that finds room.
	ChestTaken takeAll(size_t i, const ChestOpener& by);
	// The party has identified an item of it.
	void know(size_t i, const Tables& tables, const Item& unknown);

  private:
	std::vector<PlacedChest> chests_;
	std::vector<Obstacle> boxes_; // by chest
	std::map<std::string, ChestLeft> opened_; // the map's, by id: what is left in them
};

#endif
