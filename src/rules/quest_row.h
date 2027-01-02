#ifndef QUEST_ROW_H
#define QUEST_ROW_H

#include "../world/rule_names.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// The rows of quests.tsv (party_tables.h).

// A quest (plan village-quests, design.md Quests): quests.tsv's row. The person who gives it (an npcs.tsv row) shows
// its title as a tile beside their topics; its goal, its rewards and what is said at each step (src/rules/quests.h).
//
// A piece of a quest in stages (plan promotion-quests; design.md, Stages), brought whole in one go, the pieces in any
// order: so many of each item; `colours`: reagents of so many different basic colours, one each; `mixes`: so many
// different mixes of a rank (0: every one), one each, both by alchemy.tsv; `later`: something the game does not have
// yet.
struct QuestPiece {
	enum class Kind : std::uint8_t { Items, Colours, Mixes, Later };
	std::string name; // saved, and shown with its `_` as spaces ("normal potions")
	Kind kind = Kind::Items;
	std::vector<std::pair<std::string, int>> items;
	int count = 0;
	Rank rank = Rank::Normal;
};
// A craftsman of a `build` goal (plan fort-church): an npcs.tsv person; `haste`: the building takes one part in so many
// of its days with them.
struct QuestBuilder {
	std::string npc;
	int haste = 1;
};
struct QuestGoal {
	// Show (plan fort-steward): as Bring, but the party keeps the items. Raise (the same): the one item put up on the
	// map's plot (camp.h). Build (plan fort-church): a building stands on the map's plot (builders.h).
	// Keeper (plan fort-buildings): the fort's building has its keeper and, with a map, stands (fort.h).
	// Escort (plan bandit-lair): the person follows the party to who asked; the reward ends it, they go home.
	enum class Kind : std::uint8_t { Bring, Kill, Pieces, Show, Raise, Build, Keeper, Escort };
	Kind kind = Kind::Bring;
	std::vector<std::pair<std::string, int>> items; // bring: each item id and how many, taken from the grids
	std::vector<QuestPiece> pieces; // pieces: the parts, each paying its share of the experience
	std::string map; // keeper: where it has to stand too (empty: only its keeper is wanted); kill: the map (its
					 // folder's name) whose monsters...
	std::vector<std::string> monsters; // ...of these monsters.tsv ids (none: every one) are all dead
	std::string keys; // kill, from `clear` (plan fort-steward): only those whose key begins so; empty: any
	std::string plot; // raise, build: the plot of `map`
	std::string npc; // escort: who is brought, an npcs.tsv row
	std::string building; // build: the plot_buildings.tsv row that has to stand there; keeper: the one to be kept
	// build: who raises it, one of each trade, all brought to the plot by the party; none: it is ordered elsewhere.
	std::vector<std::vector<QuestBuilder>> by;
};
struct QuestRow {
	std::string id;
	std::string giver; // an npcs.tsv row; empty: the party's from a new game, no tile (plan invitation-letter)
	// The person the goal is brought to (plan kernave-duke: the duke's letter to the duke): their talk shows its tile
	// once it is given (the giver's before); empty: the giver throughout.
	std::string to;
	// The quests that must be done before the giver offers it (plan quest-deliver); empty: from the start.
	std::vector<std::string> needs;
	// The quest during which alone it is offered: that one given and not done (plan errand-gifts: the bajoras' favour
	// while the party has his letter); empty: at any time.
	std::string during;
	std::string title; // the giver's tile
	std::string award; // an awards.tsv quest row: all four get it when it is done
	QuestGoal goal;
	int advance = 0; // gold to the purse when it is taken, once (plan quest-deliver)
	std::string with; // the quest it is taken with, no tile of its own before (plan dukes-errand); empty: on its own
	std::vector<std::string> gives; // items/ ids handed to the party when it is taken (plan dukes-errand)
	int gold = 0, experience = 0; // the reward: gold to the purse, experience to each member not dead
	std::string promote; // the tier 2 class row it promotes the party's members of the class to (plan promotion-quests)
	// `promote` names a tier 2 row, and its members go on to the tier 3 row of the party's path (plan path-choice).
	bool promoteByPath = false;
	Path path = Path::None; // the path it sets for the party (plan path-choice); none: it sets none
	std::string item; // the reward's item (an items/ row), to the selected one's grid or the next one's; empty: none
	// How it moves the reputations (plan reputation), each faction id and by how much; empty: REPUTATION_QUEST up with
	// the faction of the land it was given in.
	std::vector<std::pair<std::string, int>> reputation;
	bool noReputation = false; // `none` (plan bandit-lair): it moves nobody's
	int pays = 0; // gold the party pays with the goal's items (plan bandit-lair); not met with less in the purse
	std::string offer, waiting, done; // said when it is given, asked about before the goal is met, rewarded
	std::string part; // said when a piece is taken and more are missing
	std::string joins; // the npcs.tsv person who follows the party from its reward on (plan fort-steward); empty: none
	std::string log; // its line in the quest log (the notes' Current quests, plan party-notes)
	int line = 0;
};

#endif
