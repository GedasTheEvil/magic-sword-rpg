#ifndef TALK_OPTIONS_H
#define TALK_OPTIONS_H

#include "bounties.h"
#include "character.h"
#include "inventory.h"
#include "party_names.h"
#include "shops.h"
#include "../world/map_stages.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// A person's talk as a rules model (plan talk-options): their greeting, the tiles under it (quests, Trade, Learn
// tiles, topics, Leave) and what taking one does. The view (src/game/link_screens.h) draws the list and
// passes the picked option on. The gates: the tongue (plan languages), a guild's door (plan magic-guilds) and the talk
// files' `needs` lines (talk.h). GL-free; tests/unit/talk_options_test.cpp.

// The steward's desk (plan fort-buildings, fort_page.h): the fort's plots, what is on them, the clock's day, the plot
// his menu is at. Its `text` null: not on the fort's land.
struct FortDesk {
	const RegionText* text = nullptr;
	PlotWorks* works = nullptr;
	int day = 1;
	std::string plot;
};

// Who is talked to: their row, their talk (null: no file), their shop (null: none, or met in the street) and the
// building whose services they give.
struct Talker {
	const NpcRow* person = nullptr;
	const Talk* talk = nullptr;
	const ShopRow* shop = nullptr;
	const BuildingRow* building = nullptr; // whose services they give (plan church-temple; servicesOf); null: none
	// Whose land they are in (plan reputation): a donation's and a quest's faction, a lesson's price; empty:
	// nobody's.
	std::string_view faction = {};
	double now = 0.0; // the clock's game minutes: a donation's window, how long a night is
	std::string map = {}; // its folder's name: where a follower stays (plan hirelings)
	int tax = 0; // the land's, percent on every lesson's price (plan lesson-prices)
	FindBountyPlace bountyPlace = {}; // where the month's bounty comes to stand (plan monthly-bounties)
	std::string house = {}; // the building whose screen shows them; empty: met in the street
	FortDesk fort = {}; // plan fort-buildings
};

// `building` when `person`, on its screen, gives its services (Heal, Donate, Cure, Steam); null for everyone after its
// first in npcs.tsv (plan proofs-giver: Girstautas beside the žynys).
[[nodiscard]] const BuildingRow* servicesOf(const Tables& tables, const BuildingRow* building, const NpcRow& person);

// How far the party gets with them: Foreign, no shared tongue (understands, knowledge.h): no topics, quests or
// teaching, trade still at Tongue::Foreign; Barred, a guild's keeper to a party without one of its members (admits,
// shops.h): "Members only.", Leave only. Foreign comes first.
enum class TalkAccess : std::uint8_t { Open, Foreign, Barred };
[[nodiscard]] TalkAccess talkAccess(const Talker& talker, const Party& party);
// The deal's tongue: Foreign when the party does not speak the keeper's.
[[nodiscard]] Tongue tongueOf(TalkAccess access);
// The terms member `member` trades on with them: its haggle, their tongue, the reputation with their land.
[[nodiscard]] PriceTerms dealTerms(const Talker& keeper, const Party& party, int member);

// Whether a gate holds: quest:ID given (done or not), quest:ID:done rewarded, item:ID carried by a member (carries),
// follower:ID with the party (hirelings.h), away:ID with it or left somewhere (plan fort-church).
[[nodiscard]] bool holds(const TalkNeed& need, const Party& party);
[[nodiscard]] bool holds(const std::vector<TalkNeed>& needs, const Party& party);
// Whether a person shows on their building's screen (plan kernave-duke: the steward lets the party in to the duke):
// their talk has no `admit` line, or one whose gates all hold. No talk file: shown.
[[nodiscard]] bool admitted(const Talk* talk, const Party& party);

// What they say when picked: Foreign, notUnderstood's line; Barred, "Members only."; else the first gated greeting
// that holds, or the plain one (the pool's line `pick` chooses), "..." without a talk file, and under it a teacher's
// offers (learnOffer, a line each, at the price of `selected`), a master's (trainOffer) and a hired helper's
// (hireOffer).
[[nodiscard]] std::string
talkGreeting(const Talker& talker, const Party& party, const PartyTables& tables, unsigned pick, int selected = 0);
// Whether that shows by itself on entering their building (plan building-screen): the refusals, and the greeting of one
// who has several (the rulers and the duke's steward: it follows what the party did). The others' shows on a click on
// their portrait.
[[nodiscard]] bool greetsFirst(const Talker& talker, const Party& party);

// A tile under the greeting; `id` the topic's, the quest's, the bounty's region, the knowledge's, the skill's, the
// coach's stable or the rank lesson's (rankId; empty for the others). Its icon (plan talk-tile-icons): the scroll on a
// quest and a bounty, whatever its step; the coin on a tile that takes gold on the click (Learn, Join, Train, Buy food)
// and can be paid now, or is refused for the gold alone. Not `enabled`: it cannot be taken now, its title says why; a
// purse too short shows the price in red, the title from `redFrom` on (npos: none).
struct TalkOption {
	enum class Kind : std::uint8_t {
		Cure,
		Heal,
		Donate,
		Steam,
		Topic,
		Quest,
		Bounty,
		Learn,
		Skill,
		Rank,
		Train,
		Hire,
		Trade,
		Food,
		Bed,
		Coach,
		Fort, // the steward's (plan fort-buildings, fort_page.h): his page, a plot's, an order, pulling down asked and
			  // done,
		Plot, // the taxes taken, the storage chest, a night in the dwelling
		Order,
		AskPullDown,
		PullDown,
		Taxes,
		Storage,
		Rest,
		LearnMenu, // "Learn skills": opens the submenu (TalkMenu::Learn)
		Back, // closes it
		Leave
	};
	Kind kind = Kind::Leave;
	std::string id;
	std::string title;
	enum class Icon : std::uint8_t { None, Quest, Coin };
	Icon icon = Icon::None;
	bool enabled = true;
	std::size_t redFrom = std::string::npos;
	bool operator==(const TalkOption&) const = default;
};
// Which of a person's lists shows: all but the lessons, the lessons ("Learn skills"), or one of the steward's
// (fort_page.h).
enum class TalkMenu : std::uint8_t { Main, Learn, Fort, Plot, PullDown };
// What one says in the Learn menu with no lesson left for `selected`.
constexpr const char* NOTHING_TO_TEACH = "I have nothing more to teach you.";
// The tiles, in one order for everyone (plan building-screen):
// 1. the paid services: Buy food (a shop with a fill price), Rent a room (one with a bed: plan tavern-bed), Trade (a
//    shop that sells, buys or identifies), a herb woman's Cure (afflictions.h), a church's or temple's Heal and Donate
//    (the building's prices, temple.h), a bathhouse's steam bath (bathhouse.h), a training hall master's Train tile
//    (plan training-hall), the ranks they train (plan rank-trainers), a guild's membership (knowledge.h), Hire (plan
//    hirelings); the steward's (plan fort-buildings, addSteward); a stable's coach after them (addCoach);
// 2. "Learn skills", never greyed, where they teach a skill or a knowledge;
// 3. the quests they give, the finished ones last; the month's bounty (plan monthly-bounties, drawn by offerBounty)
//    before the finished ones, paid after them;
// 4. the topics whose gates hold, in the talk file's order; Leave last.
// The Learn menu: the knowledge, then the skills taught (at the price of `selected`: plan lesson-prices) that
// `selected` does not have and their class can learn; Back, Leave.
// Without a shared tongue: food to steam bath only. Barred, or no talk file: Leave alone. A lesson says whether
// `selected` can take it (plan talk-tile-icons).
[[nodiscard]] std::vector<TalkOption> talkOptions(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int selected = 0,
	TalkMenu menu = TalkMenu::Main
);

// A Learn or rank tile's info box (a right-click; plan weapon-armour-ranks): the skill and what its ranks do
// (skillText), then where `c` stands in it ("Darius: level 4, Normal"). Empty for another tile.
[[nodiscard]] std::string lessonInfo(const PartyTables& tables, const Character& c, const TalkOption& option);

// A stable's tile for a coach to `place` (the region's shown name; plan coach): greyed, its price red, when the purse
// is short. The building's, not a person's: taking it is the view's (coachTrip, links.h).
[[nodiscard]] TalkOption coachOption(const CoachRoute& route, const std::string& place, const Party& party);

// Puts a stable's coach among the tiles: the last service, before "Learn skills".
void addCoach(std::vector<TalkOption>& options, TalkOption coach);

// What taking a tile did, for the view: Show (a topic, a quest's step) shows `said` with the tile picked; Trade opens
// the shop's page; Leave closes; Stay keeps what is shown. `message` for the message line (empty: none).
struct TalkAct {
	// Learn, Back: the submenu opened, closed; Menu: one of the steward's (`menu`, `plot`), with `said` as its text if
	// there is any; Storage: the fort's storage chest opens (plan fort-buildings).
	enum class Then : std::uint8_t { Stay, Show, Trade, Learn, Back, Leave, Menu, Storage };
	Then then = Then::Stay;
	std::string said;
	std::string message;
	double minutes = 0.0; // what it took: a rented room's night (bedMinutes, rest.h), a steam bath; the caller passes
						  // it on the clock
	TalkMenu menu = TalkMenu::Main;
	std::string plot;
	std::string built; // the plot that changed: the map is to be staged anew
};
// Takes it: a topic says its text, a quest goes a step on (talkQuest, quests.h; a bounty: talkBounty, bounties.h;
// `cells` the reward item's cells, `selected` gets it first), a Learn tile has `selected` learn it (learn, knowledge.h;
// a skill: learnSkill, skill_teachers.h; a rank: learnRank, rank_trainers.h), a Train tile has `selected` train a level
// (trainLevel, training.h), Buy food fills the party's food up to the shop's days, Rent a room rests the party, Cure
// cures it, Heal heals the party, Donate gives the gold (temple.h), Steam bathes the party (bathhouse.h). A tile not
// `enabled` does nothing.
TalkAct
act(const TalkOption& option,
	const Talker& talker,
	Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int selected,
	const std::function<ItemCells(const ItemRow&)>& cells);

// Every `needs` and `admit` gate names a quest in quests.tsv or an item in items/: errors as
// `<talkDir>/vaidotas.txt:12: needs:
// ...`.
void checkTalkNeeds(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
);

#endif
