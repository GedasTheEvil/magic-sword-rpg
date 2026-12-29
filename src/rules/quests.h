#ifndef QUESTS_H
#define QUESTS_H

#include "character.h"
#include "inventory.h"
#include "party_names.h"
#include "../world/map_lines.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Quests (plan village-quests, design.md Quests): quests.tsv's rows (QuestRow, quest_row.h), the party's progress
// (Party::quests). A quest's giver shows its title as a tile; a click on it goes a step on: it is given (the offer),
// asked about while its goal is not met (waiting), rewarded once it is (done: the bring goal's items taken from the
// grids, the gold, each living member's experience, the item, the award to all four), thanked for after (done again).
// A kill goal is met once no monster of its ids lives on its map while the party is there; it stays met, given or not.
// GL-free; tests/unit/quests_test.cpp.

// quests.tsv's columns: id, giver, to, title, award, goal, gold, experience, item, offer, waiting, done, log, needs
// (quests done before it is offered) advance (gold when it is taken) and
// reputation (`FACTION:+N[,FACTION:-N]...`, plan reputation), promote and part (plan promotion-quests), with (taken
// together with that quest) and gives (items handed over when it is taken; both plan dukes-errand), during (offered
// while that quest is given and not done, plan errand-gifts), path (christian or pagan: the party takes it, plan
// path-choice), joins (who follows the party once it is done, plan fort-steward). The goal is `bring ITEM N [ITEM
// N]...`, `show ITEM N...` (kept), `kill MAP [MONSTER]...`, `clear MAP KEY* [MONSTER]...` (those of the map's keys),
// `raise ITEM MAP PLOT` (camp.h), `build BUILDING MAP PLOT [by WHO...]` (builders.h; WHO one person or a choice,
// `eckart` or `domazhir|dailius:2`, `:N` N times as fast), `keeper BUILDING [MAP]` (fort.h) or `pieces NAME WHAT | NAME
// WHAT...` (QuestPiece). Its own errors (a bad goal, an id again) into `errors`.
std::vector<QuestRow> parseQuests(std::string_view text, MapErrors& errors);

// The quests against the other tables: a giver in npcs.tsv, `needs` naming other quests with no circle, a goal's items
// and monsters, a kill goal's map in `mapsDir`, the reward's item and factions. Errors as `<tablesDir>/quests.tsv:4:
// giver: ...`.
void checkQuests(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	const std::string& mapsDir,
	std::vector<std::string>& errors
);

// Whether the quest is done (rewarded): what a quest's `needs`, a region's locked edge and a locked coach ask (plan
// travel-locks).
[[nodiscard]] bool questDone(const Party& party, std::string_view quest);
// Whether its `needs` are all done (plan quest-deliver), and its `during` quest given and not done (plan errand-gifts),
// and its path rule holds (plan path-choice): one that sets the path only while the party has none, one that promotes
// by it only once it has one.
[[nodiscard]] bool questOpen(const Party& party, const QuestRow& quest);

// What the quests and a region say of each other: the plots the goals `raise` and `build` name are there and take that
// building (plan fort-church); the ways a quest opens (plan travel-locks) name one of quests.tsv: a region's `edge ...
// needs QUEST` lines and its lines' `from` and `until QUEST` (plan map-stages; errors as
// `<dir>/region.map:20: ...`), the coaches of buildings.tsv (as `<tablesDir>/buildings.tsv:9: ...`).
void checkEdgeQuests(
	const PartyTables& partyTables,
	const Region& region,
	const std::string& dir,
	std::vector<std::string>& errors
);
struct IndoorMap; // ../world/indoor.h
// The same of an indoor map's chests, their `from QUEST` (plan bandit-lair).
void checkChestQuests(
	const PartyTables& partyTables,
	const IndoorMap& map,
	const std::string& dir,
	std::vector<std::string>& errors
);
void checkCoachQuests(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::string& tablesDir,
	std::vector<std::string>& errors
);

enum class QuestStep : std::uint8_t { Offer, Waiting, Ready, Done };
// Where the party is with a quest: not given yet, given and its goal not met, met (ready for the reward), rewarded.
// One in pieces waits until its last piece is brought.
[[nodiscard]] QuestStep questStep(const Party& party, const QuestRow& quest);

// How many of the item (its id) the party's grids hold (the dolls left out).
[[nodiscard]] int countInGrids(const Party& party, std::string_view item);

// Takes `n` of the item out of the grids, the first member's first.
void takeFromGrids(Party& party, std::string_view item, int n);

// Who shows the quest's tile now: its giver until it is given, then its `to` person (plan kernave-duke; none: the
// giver still). Empty: nobody (a quest without a giver or a `to`).
[[nodiscard]] const std::string& questHolder(const Party& party, const QuestRow& quest);
// The quests whose tiles person `npc` shows now (questHolder; not one still to be given whose needs are not done), in
// the table's order.
[[nodiscard]] std::vector<const QuestRow*>
questsOf(const PartyTables& tables, const Party& party, std::string_view npc);
// The quest and the ones taken with it (their `with`, plan dukes-errand), it first, in the table's order.
[[nodiscard]] std::vector<const QuestRow*> takenTogether(const PartyTables& tables, const QuestRow& quest);
// The quests given and not done (the log's Current quests), in the table's order.
[[nodiscard]] std::vector<const QuestRow*> currentQuests(const PartyTables& tables, const Party& party);
[[nodiscard]] int questsDone(const Party& party);

// The items a piece takes out of the grids when the party holds all of it; none when it does not.
[[nodiscard]] std::optional<std::vector<std::pair<std::string, int>>>
pieceHeld(const Tables& tables, const Party& party, const QuestPiece& piece);
// "Brought: fire. Missing: air, water, earth."; empty for a quest not in pieces.
[[nodiscard]] std::string piecesText(const Party& party, const QuestRow& quest);
// The quest's line in the log: its `log`, with "(1 of 4)" for one in pieces, how a building to `build` by craftsmen
// goes on (plan fort-church).
[[nodiscard]] std::string questLogLine(const Party& party, const QuestRow& quest);

// The class row the quest promotes to, for a party on `path`: its `promote` row, or by the path the tier 3 row after it
// (plan path-choice). Null: it promotes to none, or not without a path.
[[nodiscard]] const ClassRow* promotionOf(const PartyTables& tables, const QuestRow& quest, Path path);
// The promotion to the tier 2 or 3 row `to` (MM's: every member of the class at once): each member of the row it
// promotes from, changed (changeClass) and given the award `promotion_<row>`; a party with no member of the class: all
// four the award `honorary_<row>`. The message line's text; empty when its members of the class were promoted before.
std::string promoteParty(const PartyTables& tables, Party& party, const ClassRow& to);

// The quest's tile clicked: a step on (questStep). What the giver says, and the message line's text (empty: none).
struct QuestTalk {
	std::string said, message;
};
// `cells` gives the reward item's grid cells; `selected` who gets it first. A reward item with no room anywhere
// keeps the quest ready: the message says so and nothing is taken or given; the same with what a quest `gives` when it
// is taken: not taken then.
QuestTalk talkQuest(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int selected,
	const QuestRow& quest,
	const std::function<ItemCells(const ItemRow&)>& cells,
	std::string_view faction = {} // whose land the talk is in (plan reputation)
);

// Whether the map's monsters of `ids` (none: any) whose keys begin with `keys` are all dead, at least one placed
// (FightState::cleared).
using Cleared = std::function<bool(const std::vector<std::string>& ids, const std::string& keys)>;
// On map `map` (its folder's name): each kill goal there that `cleared` says is done is met from now on. The quests
// met now.
std::vector<const QuestRow*>
markKills(const PartyTables& tables, Party& party, std::string_view map, const Cleared& cleared);

// A quest item the party has no use for (plan fort-steward): it carries one, or every quest that asks for it is done. A
// shop leaves it off its shelf, for nobody would buy it back. False for any other item.
[[nodiscard]] bool questItemSpare(const PartyTables& tables, const Party& party, const ItemRow& item);

#endif
