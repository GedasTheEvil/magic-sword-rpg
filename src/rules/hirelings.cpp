#include "hirelings.h"

#include "../core/paths.h"
#include "magic.h"
#include "rest.h"
#include "../world/tsv.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "party_tables.h"
#include "quest_row.h"
#include "shop_row.h"
#include "../world/map_lines.h"
#include "../world/tables.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <optional>
#include <ranges>

namespace {

constexpr int MAX_HELP = 100; // the most a skill or a spell's level in the table

std::vector<std::string> split(std::string_view text, char by) {
	std::vector<std::string> out;
	for (const auto part : std::views::split(text, by))
		out.emplace_back(part.begin(), part.end());
	return out;
}

std::optional<int> positive(std::string_view text) {
	int n = 0;
	const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), n);
	if (ec != std::errc{} || end != text.data() + text.size() || n < 1 || n > MAX_HELP)
		return std::nullopt;
	return n;
}

// `repair+5,learning+1`.
void readSkills(TsvReader& r, HirelingRow& row) {
	if (!r.has("skills"))
		return;
	for (const std::string& word : split(r.cell("skills"), ',')) {
		const size_t plus = word.find('+');
		const auto* skill = std::ranges::find(SKILL_NAMES, word.substr(0, plus));
		const std::optional<int> n = plus == std::string::npos ? std::nullopt : positive(word.substr(plus + 1));
		if (skill == SKILL_NAMES.begin() || skill == SKILL_NAMES.end() || !n)
			r.error("skills", "'" + word + "' is not SKILL+N");
		else
			row.skills.emplace_back(static_cast<Skill>(skill - SKILL_NAMES.begin()), *n);
	}
}

// `heal:5:expert`.
void readSpell(TsvReader& r, HirelingRow& row) {
	if (!r.has("spell"))
		return;
	const std::vector<std::string> parts = split(r.cell("spell"), ':');
	const std::optional<int> level = parts.size() == 3 ? positive(parts[1]) : std::nullopt;
	const auto* rank = parts.size() == 3 ? std::ranges::find(RANK_NAMES, parts[2]) : RANK_NAMES.end();
	if (!level || rank == RANK_NAMES.end()) {
		r.error("spell", "'" + std::string(r.cell("spell")) + "' is not SPELL:LEVEL:RANK");
		return;
	}
	row.spell = parts[0];
	row.casts = {*level, static_cast<Rank>(rank - RANK_NAMES.begin())};
}

const Hireling* inSlot(const Party& party, int slot) {
	return slot >= 0 && slot < static_cast<int>(party.hirelings.size()) ? &party.hirelings[static_cast<size_t>(slot)]
																		: nullptr;
}

std::string nameOf(const Tables& tables, std::string_view npc) {
	const NpcRow* row = tables.npc(npc);
	return row != nullptr ? row->name : std::string(npc);
}

} // namespace

std::vector<HirelingRow> parseHirelings(std::string_view text, MapErrors& errors) {
	constexpr TsvColumn COLUMNS[] = {
		{"id", true},
		{"name", true},
		{"fee", true},
		{"share", true},
		{"skills"},
		{"spell"},
		{"meals"},
		{"days"},
		{"text", true},
	};
	const TsvText tsv = splitTsv(text, errors);
	TsvReader r(tsv, COLUMNS, errors);
	std::vector<HirelingRow> rows;
	for (const TsvRow& line : tsv.rows) {
		if (!r.headerOk())
			break;
		r.select(line);
		HirelingRow h;
		h.line = line.line;
		h.id = r.id("id");
		h.name = r.text("name");
		h.fee = r.integer("fee", 1, 1'000'000, 1);
		h.share = r.integer("share", 0, 50, 0);
		readSkills(r, h);
		readSpell(r, h);
		h.meals = r.integer("meals", 0, PARTY_SIZE, 0);
		h.days = r.integer("days", 0, 100, 0);
		h.text = r.text("text");
		if (r.rowOk() && std::ranges::contains(rows, h.id, &HirelingRow::id))
			r.error("id", "'" + h.id + "' again");
		if (r.rowOk())
			rows.push_back(std::move(h));
	}
	return rows;
}

namespace {

// Why the people of this talk cannot be hired; empty: they can.
std::string hireFault(const PartyTables& partyTables, const Tables& tables, const std::string& talkId, const Talk& t) {
	const HirelingRow* row = partyTables.hireling(t.hire);
	if (row == nullptr)
		return "no profession '" + t.hire + "' in hirelings.tsv";
	if (!row->spell.empty()) {
		const SpellRow* spell = tables.spell(row->spell);
		if (spell == nullptr || spell->effect != SpellEffect::Heal)
			return "hirelings.tsv: '" + row->spell + "' is no healing spell of spells.tsv";
	}
	int people = 0;
	for (const NpcRow& n : tables.npcs) {
		if (n.talk != talkId)
			continue;
		people++;
		if (std::ranges::any_of(partyTables.quests, [&](const QuestRow& q) { return q.giver == n.id || q.to == n.id; }))
			return n.id + " has a quest: hired, nobody could end it";
		if (std::ranges::contains(partyTables.shops, n.id, &ShopRow::keeper))
			return n.id + " keeps a shop";
	}
	return people == 1 ? std::string{} : "a talk file of one person only";
}

} // namespace

void checkHires(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	for (const auto& [id, t] : talk) {
		const auto fail = [&](int line, const std::string& what) {
			errors.push_back(std::format("{}:{}: {}", Paths::find(talkDir, id + ".txt"), line, what));
		};
		if (!t.hire.empty())
			if (const std::string fault = hireFault(partyTables, tables, id, t); !fault.empty())
				fail(t.hireLine, "hire: " + fault);
		for (const Topic& topic : t.topics)
			for (const std::string& who : {topic.follow, topic.stays})
				if (!who.empty())
					if (const NpcRow* row = tables.npc(who); row == nullptr || row->model.empty())
						fail(topic.line, "follow, stays: no person '" + who + "' with a model in npcs.tsv");
	}
	for (const QuestRow& q : partyTables.quests) // plan fort-church
		for (const std::vector<QuestBuilder>& trade : q.goal.by)
			for (const QuestBuilder& who : trade) {
				const NpcRow* row = tables.npc(who.npc);
				if (row == nullptr)
					continue; // checkQuests says so
				const auto words = talk.find(row->talk);
				if (words != talk.end() && !std::ranges::contains(words->second.topics, who.npc, &Topic::follow))
					errors.push_back(
						std::format(
							"{}: no topic with 'follow {}': quest {} needs them",
							Paths::find(talkDir, row->talk + ".txt"),
							who.npc,
							q.id
						)
					);
			}
}

bool follows(const Party& party, std::string_view npc) { return std::ranges::contains(party.followers, npc); }

bool withParty(const Party& party, std::string_view npc) {
	return follows(party, npc) || std::ranges::contains(party.hirelings, npc, &Hireling::npc);
}

bool leftForFort(const Party& party, std::string_view npc) {
	return std::ranges::any_of(party.fort.keepers, [&](const auto& k) { return k.second.from == npc; });
}

bool away(const Party& party, std::string_view npc) {
	return withParty(party, npc) || party.settled.contains(std::string(npc)) || leftForFort(party, npc);
}

std::vector<const NpcRow*> peopleAt(const Tables& tables, const Party& party, std::string_view id) {
	std::vector<const NpcRow*> out;
	for (const NpcRow& n : tables.npcs) {
		const auto quest = party.quests.find(n.movesOnce);
		const bool moved = !n.movesTo.empty() && quest != party.quests.end() && quest->second.done;
		if ((moved ? n.movesTo : n.building) == id && !away(party, n.id))
			out.push_back(&n);
	}
	if (const auto keeper = party.fort.keepers.find(std::string(id)); keeper != party.fort.keepers.end())
		if (const NpcRow* row = tables.npc(keeper->second.npc)) // plan fort-buildings: the keeper before the guests
			out.insert(out.begin(), row);
	return out;
}

std::vector<std::string> company(const Party& party) {
	std::vector<std::string> out;
	out.reserve(party.hirelings.size() + party.followers.size());
	for (const Hireling& h : party.hirelings)
		out.push_back(h.npc);
	out.insert(out.end(), party.followers.begin(), party.followers.end());
	return out;
}

HireCheck canHire(const Party& party, const HirelingRow& row) {
	if (static_cast<int>(party.hirelings.size()) >= HIRELING_SLOTS)
		return HireCheck::Slots;
	return party.gold < row.fee ? HireCheck::Gold : HireCheck::Ok;
}

HireCheck hire(const PartyTables& tables, Party& party, std::string_view npc, const HirelingRow& row) {
	const HireCheck check = canHire(party, row);
	if (check != HireCheck::Ok)
		return check;
	party.gold -= row.fee;
	party.hirelings.push_back({std::string(npc), row.id});
	applyHelp(tables, party);
	return check;
}

bool dismiss(const PartyTables& tables, Party& party, int slot) {
	if (inSlot(party, slot) == nullptr)
		return false;
	party.hirelings.erase(party.hirelings.begin() + slot);
	applyHelp(tables, party);
	return true;
}

void follow(Party& party, std::string_view npc) {
	party.settled.erase(std::string(npc));
	if (!follows(party, npc))
		party.followers.emplace_back(npc);
}

void leave(Party& party, std::string_view npc) { std::erase(party.followers, npc); }

void stay(Party& party, std::string_view npc, std::string_view map, float x, float z) {
	leave(party, npc);
	party.settled[std::string(npc)] = {std::string(map), x, z};
}

void applyHelp(const PartyTables& tables, Party& party) {
	party.help = {};
	std::array<int, SKILLS> aid{};
	for (const Hireling& h : party.hirelings)
		if (const HirelingRow* row = tables.hireling(h.profession)) {
			party.help.meals += row->meals;
			party.help.days += row->days;
			for (const auto& [skill, levels] : row->skills)
				aid[static_cast<size_t>(skill)] += levels;
		}
	for (Character& c : party.members)
		c.aid = aid;
}

int hirelingsCut(const PartyTables& tables, const Party& party, int gold) {
	int percent = 0;
	for (const Hireling& h : party.hirelings)
		if (const HirelingRow* row = tables.hireling(h.profession))
			percent += row->share;
	return std::min((std::max(gold, 0) * percent + 99) / 100, std::max(gold, 0) / 2);
}

std::string askHireling(
	const Tables& tables,
	const PartyTables& partyTables,
	Party& party,
	int slot,
	int day,
	double now,
	Rng& rng
) {
	if (inSlot(party, slot) == nullptr)
		return {};
	Hireling& h = party.hirelings[static_cast<size_t>(slot)];
	const HirelingRow* row = partyTables.hireling(h.profession);
	const std::string name = nameOf(tables, h.npc);
	if (row == nullptr)
		return {};
	const SpellRow* spell = row->spell.empty() ? nullptr : tables.spell(row->spell);
	if (spell == nullptr)
		return name + ": " + row->text;
	if (h.castDay == day)
		return name + " has healed today and needs a night's rest";
	int worst = -1;
	for (int i = 0; i < PARTY_SIZE; i++) {
		const Character& c = party.members[static_cast<size_t>(i)];
		const auto lost = [&](int m) {
			const Character& who = party.members[static_cast<size_t>(m)];
			return who.healthMax - who.health;
		};
		if (eats(c) && lost(i) > 0 && (worst < 0 || lost(i) > lost(worst)))
			worst = i;
	}
	if (worst < 0)
		return "Nobody needs " + name + "'s help";
	Character& c = party.members[static_cast<size_t>(worst)];
	const int before = c.health;
	const PartyCast cast = castOnParty(tables, partyTables, party, worst, worst, *spell, now, rng, row->casts);
	if (!cast.worked)
		return cast.text;
	h.castDay = day;
	return std::format("{} heals {} for {}", name, c.name, c.health - before);
}

std::string hireOffer(const HirelingRow& row) {
	return std::format(
		"{} for hire: {} gold, then {}% of the gold you find. {}",
		row.name,
		row.fee,
		row.share,
		row.text
	);
}

std::string hireTitle(const HirelingRow& row, HireCheck check) {
	return check == HireCheck::Slots ? "Two are hired already" : std::format("Hire for {}", row.fee);
}

std::string dismissQuestion(const Tables& tables, const PartyTables& partyTables, const Hireling& h) {
	const HirelingRow* row = partyTables.hireling(h.profession);
	const std::string name = nameOf(tables, h.npc);
	if (row == nullptr)
		return "Send " + name + " home?";
	return std::format(
		"{} ({}, {}% of the gold found). {} Send {} home?",
		name,
		row->name,
		row->share,
		row->text,
		name
	);
}

std::string followersText(const Tables& tables, const Party& party) {
	std::string text;
	for (const std::string& npc : party.followers)
		text += (text.empty() ? "Following: " : ", ") + nameOf(tables, npc);
	return text;
}
