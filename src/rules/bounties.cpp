#include "bounties.h"

#include "party_tables.h"
#include "../core/paths.h"
#include "../world/calendar.h"
#include "../world/monster_row.h"
#include "../world/tables.h"
#include "../world/tsv.h"
#include <algorithm>
#include <filesystem>
#include <format>
#include <set>
#include <utility>

std::vector<BountyRow> parseBounties(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {{"region", true}, {"monster", true}, {"level", true}};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<BountyRow> rows;
	for (const TsvRow& line : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(line);
		BountyRow b;
		b.line = line.line;
		b.region = r.id("region");
		b.monster = r.id("monster");
		b.level = r.integer("level", 1, 100, 1);
		if (r.rowOk() && std::ranges::any_of(rows, [&](const BountyRow& o) {
				return o.region == b.region && o.monster == b.monster;
			}))
			r.error("monster", "'" + b.monster + "' again in " + b.region);
		if (r.rowOk())
			rows.push_back(std::move(b));
	}
	return rows;
}

namespace {

// What is wrong with a row; empty: nothing.
std::string rowFault(const Tables& tables, const BountyRow& row, const std::string& mapsDir) {
	if (!std::filesystem::exists(Paths::findDir(mapsDir, row.region) + "/region.map"))
		return "region: no region '" + row.region + "'";
	const MonsterRow* monster = tables.monster(row.monster);
	if (monster == nullptr)
		return "monster: no '" + row.monster + "' in monsters.tsv";
	if (monster->temper != Temper::Hostile || monster->speed <= 0.f)
		return "monster: '" + row.monster + "' does not go for anyone";
	return {};
}

std::vector<const BountyRow*> rowsFor(const PartyTables& tables, std::string_view region, int level) {
	std::vector<const BountyRow*> out;
	for (const BountyRow& row : tables.bounties)
		if (row.region == region && row.level <= level)
			out.push_back(&row);
	return out;
}

// "a pack leader", "an old giant bear": a row's name within a sentence.
std::string withArticle(std::string name) {
	if (!name.empty() && name[0] >= 'A' && name[0] <= 'Z')
		name[0] = static_cast<char>(name[0] - 'A' + 'a');
	const bool vowel = !name.empty() && std::string_view("aeiou").contains(name[0]);
	return (vowel ? "an " : "a ") + name;
}

std::string nameOf(const Tables& tables, const std::string& monster) {
	const MonsterRow* row = tables.monster(monster);
	return row != nullptr ? row->name : monster;
}

int goldOf(const Tables& tables, const Bounty& bounty) {
	const MonsterRow* row = tables.monster(bounty.monster);
	return row != nullptr ? bountyGold(*row) : BOUNTY_GOLD_LEAST;
}

void fill(std::string& text, std::string_view mark, const std::string& with) {
	for (size_t at = 0; (at = text.find(mark, at)) != std::string::npos; at += with.size())
		text.replace(at, mark.size(), with);
}

// The giver's words with the bounty's monster, place, gold and time in them (the marks: talk.h).
std::string filled(const Tables& tables, std::string text, const Bounty& bounty, int today) {
	fill(text, "{monster}", withArticle(nameOf(tables, bounty.monster)));
	fill(text, "{place}", bounty.place);
	fill(text, "{gold}", std::to_string(goldOf(tables, bounty)));
	const bool monthsEnd = bountyMonth(bounty.lastDay) == bountyMonth(today) &&
						   bountyMonth(bounty.lastDay + 1) != bountyMonth(today);
	const int left = bounty.lastDay - today;
	fill(
		text,
		"{time}",
		monthsEnd	? "before the month is out"
		: left <= 0 ? "before the day is out"
					: std::format("within {} day{}", left, left == 1 ? "" : "s")
	);
	return text;
}

} // namespace

void checkBounties(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& tablesDir,
	const std::string& talkDir,
	const std::string& mapsDir,
	std::vector<std::string>& errors
) {
	std::map<std::string, int> regions; // and the line of the first row
	for (const BountyRow& row : partyTables.bounties) {
		regions.emplace(row.region, row.line);
		if (const std::string fault = rowFault(tables, row, mapsDir); !fault.empty())
			errors.push_back(std::format("{}/bounties.tsv:{}: {}", tablesDir, row.line, fault));
	}
	std::set<std::string> given;
	for (const auto& [id, t] : talk) {
		if (t.bounty.region.empty())
			continue;
		const auto fail = [&](const std::string& what) {
			errors.push_back(std::format("{}:{}: bounty: {}", Paths::find(talkDir, id + ".txt"), t.bounty.line, what));
		};
		if (!regions.contains(t.bounty.region))
			fail("no monsters for '" + t.bounty.region + "' in bounties.tsv");
		else if (!given.insert(t.bounty.region).second)
			fail("somebody else gives " + t.bounty.region + "'s");
	}
	for (const auto& [region, line] : regions) {
		const auto fail = [&](const char* what) {
			errors.push_back(std::format("{}/bounties.tsv:{}: region: {} {}", tablesDir, line, region, what));
		};
		if (rowsFor(partyTables, region, 1).size() < 2)
			fail("needs two monsters of level 1, or one comes twice running");
		if (!given.contains(region))
			fail("has no giver (a talk file's `bounty` blocks)");
	}
}

int bountyGold(const MonsterRow& monster) {
	const int gold = (2 * monster.xp + BOUNTY_GOLD_STEP / 2) / BOUNTY_GOLD_STEP * BOUNTY_GOLD_STEP;
	return std::clamp(gold, BOUNTY_GOLD_LEAST, BOUNTY_GOLD_MOST);
}

int bountyMonth(int gameDay) {
	const Date date = dateOf(gameDay);
	return date.year * MONTHS + date.month - 1;
}

int bountyLastDay(int gameDay) {
	Date end = dateOf(gameDay);
	end.day = MONTH_DAYS[end.month - 1];
	return std::max(gameDayOf(end), gameDay + BOUNTY_DAYS);
}

std::string bountyKey(const Bounty& bounty) { return std::format("{}{}", BOUNTY_KEY, bounty.month); }

const Bounty* bountyOf(const Party& party, std::string_view region) {
	const auto it = party.bounties.regions.find(std::string(region));
	return it == party.bounties.regions.end() ? nullptr : &it->second;
}

void offerBounty(const PartyTables& partyTables, Party& party, const std::string& region, int today) {
	const Bounty* now = bountyOf(party, region);
	if (now != nullptr && (now->step == BountyStep::Taken || now->step == BountyStep::Killed))
		return;
	const int month = bountyMonth(today);
	if (now != nullptr && now->month == month)
		return;
	const int level = std::ranges::min_element(party.members, {}, &Character::level)->level;
	std::vector<const BountyRow*> rows = rowsFor(partyTables, region, level);
	if (now != nullptr && rows.size() > 1)
		std::erase_if(rows, [&](const BountyRow* row) { return row->monster == now->monster; });
	if (rows.empty())
		return;
	const BountyRow& row = *rows[static_cast<size_t>(party.bounties.rng.below(static_cast<int>(rows.size())))];
	Bounty drawn;
	drawn.month = month;
	drawn.monster = row.monster;
	party.bounties.regions[region] = std::move(drawn);
}

std::vector<std::string> lapseBounties(Party& party, int today, std::string_view except) {
	std::vector<std::string> left;
	for (auto& [region, bounty] : party.bounties.regions)
		if (bounty.step == BountyStep::Taken && today > bounty.lastDay && region != except) {
			bounty.step = BountyStep::Lapsed;
			left.push_back(region);
		}
	return left;
}

std::string bountyTitle(const Tables& tables, const Bounty& bounty) {
	if (bounty.month == 0 || bounty.step == BountyStep::Lapsed)
		return {};
	if (bounty.step == BountyStep::Paid)
		return "The month's bounty";
	return std::format("Bounty of {} gold: {}", goldOf(tables, bounty), nameOf(tables, bounty.monster));
}

BountyTalk talkBounty(const Tables& tables, Party& party, const Talk& talk, int today, const FindBountyPlace& find) {
	const auto it = party.bounties.regions.find(talk.bounty.region);
	if (it == party.bounties.regions.end())
		return {};
	Bounty& bounty = it->second;
	const int gold = goldOf(tables, bounty);
	switch (bounty.step) {
	case BountyStep::Offered: {
		const std::optional<BountyPlace> at = find ? find(party.bounties.rng) : std::nullopt;
		if (!at)
			return {"Nobody can say where it went. Ask me again tomorrow.", {}};
		bounty.step = BountyStep::Taken;
		bounty.x = at->x;
		bounty.z = at->z;
		bounty.land = at->land;
		bounty.place = at->place;
		bounty.lastDay = bountyLastDay(today);
		return {
			filled(tables, talk.bounty.offer, bounty, today),
			std::format("New bounty: {}, {} gold", nameOf(tables, bounty.monster), gold)
		};
	}
	case BountyStep::Taken:
		return {filled(tables, talk.bounty.waiting, bounty, today), {}};
	case BountyStep::Killed:
		bounty.step = BountyStep::Paid;
		party.gold += gold;
		party.bounties.collected++;
		party.bounties.gold += gold;
		return {filled(tables, talk.bounty.done, bounty, today), std::format("Bounty: {} gold", gold)};
	case BountyStep::Paid:
		return {BOUNTY_PAID, {}};
	case BountyStep::Lapsed:
		break;
	}
	return {};
}

std::vector<std::string> bountyLog(const Tables& tables, const Party& party) {
	std::vector<std::string> lines;
	for (const auto& [region, b] : party.bounties.regions)
		if (b.step == BountyStep::Taken)
			lines.push_back(
				std::format("Bounty in {}: {}, {} of its giver", b.land, nameOf(tables, b.monster), b.place)
			);
		else if (b.step == BountyStep::Killed)
			lines.push_back(
				std::format(
					"Bounty in {}: {} killed, {} gold to fetch",
					b.land,
					nameOf(tables, b.monster),
					goldOf(tables, b)
				)
			);
	return lines;
}

std::string bountiesCollected(const Party& party) {
	const BountyBook& book = party.bounties;
	return book.collected > 0 ? std::format("Bounties collected: {}, {} gold", book.collected, book.gold) : "";
}
