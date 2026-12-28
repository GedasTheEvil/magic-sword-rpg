#ifndef BOUNTIES_H
#define BOUNTIES_H

#include "bounty_row.h"
#include "character.h"
#include "party_names.h"
#include "../world/map_lines.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The month's bounty (plan monthly-bounties, design/quests.md): in each region of bounties.tsv one person (their talk
// file's `bounty REGION` blocks) pays for a monster that came into it, one a calendar month. The monster is drawn by
// the party's lowest level and named with its gold before the bounty is taken; taken, it gets its place on the map
// (world/bounty_place.h) and stands there (FightState::addBounty) to the month's end, BOUNTY_DAYS at the least. Killed
// in time, the gold waits as long as it takes; else it moves on. What goes on in the world: followBounties
// (world_update.h). GL-free; tests/unit/bounties_test.cpp.

constexpr int BOUNTY_DAYS = 14; // it stays at least so many days after the one it was taken on
constexpr int BOUNTY_GOLD_LEAST = 200, BOUNTY_GOLD_MOST = 2000, BOUNTY_GOLD_STEP = 50;
constexpr float BOUNTY_SEEN = 60.f; // metres from the party: this near it does not vanish when its time is up
constexpr const char* BOUNTY_PAID = "Come back next month."; // asked again after the reward

// bounties.tsv's columns: region, monster, level.
std::vector<BountyRow> parseBounties(std::string_view text, MapErrors& errors);
// The bounties against the other tables, the maps and the talk: a region that is one, a monster that hunts and walks,
// two at level 1 in each region (never the same twice running), one giver a region. Errors as `<tablesDir>/...`,
// `<talkDir>/...`.
void checkBounties(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& tablesDir,
	const std::string& talkDir,
	const std::string& mapsDir,
	std::vector<std::string>& errors
);

// Twice the monster's experience, to the nearest 50, within the limits.
[[nodiscard]] int bountyGold(const MonsterRow& monster);
// The calendar month of the clock's day, counted on over the years.
[[nodiscard]] int bountyMonth(int gameDay);
// The last day of a bounty taken on that day: the month's last, or BOUNTY_DAYS on.
[[nodiscard]] int bountyLastDay(int gameDay);
// The key of its monster (Monster::key; MapState::kills): its own each month, and on no line of the map.
[[nodiscard]] std::string bountyKey(const Bounty& bounty);
constexpr std::string_view BOUNTY_KEY = "bounty:";

// The region's bounty; null: none drawn yet.
[[nodiscard]] const Bounty* bountyOf(const Party& party, std::string_view region);
// The giver is asked on `today`: a new month's bounty drawn, unless one is taken or killed and not paid.
void offerBounty(const PartyTables& partyTables, Party& party, const std::string& region, int today);
// Those taken whose last day is past move on, but for `except`'s; the regions they left.
std::vector<std::string> lapseBounties(Party& party, int today, std::string_view except = {});

// Where a bounty's monster comes to stand, as the map finds it (the world's part).
struct BountyPlace {
	float x = 0.f, z = 0.f;
	std::string land, place; // Bounty's
};
using FindBountyPlace = std::function<std::optional<BountyPlace>(Rng& rng)>;

// Its giver's tile: "Bounty of 400 gold: Pack leader"; paid: "The month's bounty". Empty: nothing to offer.
[[nodiscard]] std::string bountyTitle(const Tables& tables, const Bounty& bounty);
// The tile taken: offered, it is taken (no place found: not now); taken, where it is again; killed, the gold; paid,
// BOUNTY_PAID. What the giver says and the message line.
struct BountyTalk {
	std::string said, message;
};
BountyTalk talkBounty(const Tables& tables, Party& party, const Talk& talk, int today, const FindBountyPlace& find);

// The quest log's lines, a bounty taken or to be paid each: "Bounty in Pagirys: Pack leader, in the woods, ... to the
// north of its giver".
[[nodiscard]] std::vector<std::string> bountyLog(const Tables& tables, const Party& party);
// "Bounties collected: 7, 3450 gold"; empty before the first.
[[nodiscard]] std::string bountiesCollected(const Party& party);

#endif
