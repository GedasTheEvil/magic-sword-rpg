#include "reputation.h"

#include "../world/game_time.h"
#include "../world/calendar_row.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <array>
#include <format>
#include <utility>

Band bandOf(int points) {
	if (points <= -25)
		return Band::Hated;
	if (points <= -6)
		return Band::Unfriendly;
	if (points <= 5)
		return Band::Neutral;
	return points <= 24 ? Band::Friendly : Band::Liked;
}

const char* bandName(Band band) {
	constexpr std::array<const char*, 5> NAMES = {"Hated", "Unfriendly", "Neutral", "Friendly", "Liked"};
	return NAMES[static_cast<size_t>(band)];
}

int reputation(const Party& party, std::string_view faction) {
	const auto it = party.standing.find(std::string(faction));
	return it == party.standing.end() ? 0 : it->second.points;
}

bool hated(const Party& party, std::string_view faction) { return bandOf(reputation(party, faction)) == Band::Hated; }

std::string changeReputation(const Tables& tables, Party& party, std::string_view faction, int by) {
	const FactionRow* row = tables.faction(faction);
	const int before = reputation(party, faction);
	const int after = std::clamp(before + by, -REPUTATION_MAX, REPUTATION_MAX);
	if (row == nullptr || after == before)
		return {};
	party.standing[row->id].points = after;
	return std::format(
		"Reputation with {} {}: {}",
		row->name,
		after > before ? "rises" : "falls",
		bandName(bandOf(after))
	);
}

std::string reputationText(const Tables& tables, const Party& party, std::string_view faction) {
	const FactionRow* row = tables.faction(faction);
	if (row == nullptr)
		return "None here";
	return std::format("{} ({})", bandName(bandOf(reputation(party, faction))), row->name);
}

int reputationPrice(const Party& party, std::string_view faction) {
	return std::clamp(reputation(party, faction), -MAX_REPUTATION_PRICE, MAX_REPUTATION_PRICE);
}

bool isOutlaw(const Tables& tables, const NpcRow& walker) {
	const MonsterRow* fights = tables.monster(walker.fights);
	return fights != nullptr && fights->outlaw;
}

WalkerAttacked walkerAttacked(const Tables& tables, Party& party, std::string_view faction, const NpcRow& walker) {
	if (isOutlaw(tables, walker))
		return {.alone = true, .message = {}};
	return {.alone = false, .message = changeReputation(tables, party, faction, REPUTATION_ATTACK)};
}

int donationPoints(int donations) {
	int points = 0;
	while (points < DONATION_POINTS && donations >= (2 << (points + 1)) - 2) // point N: 2 + 4 + ... + 2^N
		points++;
	return points;
}

std::string donated(const Tables& tables, Party& party, std::string_view faction, double now) {
	if (tables.faction(faction) == nullptr)
		return {};
	FactionStanding& s = party.standing[std::string(faction)];
	if (s.donations == 0 || now >= s.donatedFrom + static_cast<double>(DONATION_DAYS) * MINUTES_PER_DAY) {
		s.donations = 0;
		s.donatedFrom = now;
	}
	const int before = donationPoints(s.donations);
	s.donations++;
	return changeReputation(tables, party, faction, donationPoints(s.donations) - before);
}

std::vector<std::string> pathChosen(const Tables& tables, Party& party, Path path) {
	if (path == Path::None)
		return {};
	const int order = path == Path::Light ? REPUTATION_PATH : -REPUTATION_PATH;
	std::vector<std::string> said;
	for (const auto& [faction, by] : {std::pair{GERMANIC, order}, std::pair{BALTIC, -order}})
		if (std::string text = changeReputation(tables, party, faction, by); !text.empty())
			said.push_back(std::move(text));
	return said;
}
