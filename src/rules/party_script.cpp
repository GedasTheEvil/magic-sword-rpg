#include "party_script.h"
#include "turns.h"
#include "awards.h"
#include "character_screen.h"
#include "fort.h"
#include "hirelings.h"
#include "inventory.h"
#include "item.h"
#include "party_path.h"
#include "party_tables.h"
#include "shop_row.h"
#include "reputation.h"
#include "../core/paths.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <utility>

using script::Cmd;
using script::Command;

void PartyScript::refuse(const Command& c, const std::string& why) const {
	errors.push_back(std::format("{} line {}: {}: {}", path, c.line, c.text, why));
}

void PartyScript::changeClasses(const PartyTables& tables, Party& party) const {
	for (const Command& c : setup()) {
		if (c.cmd != Cmd::Class)
			continue;
		const ClassRow* row = tables.classRow(c.word);
		if (row == nullptr) {
			refuse(c, std::format("no class '{}' in classes.tsv", c.word));
			continue;
		}
		Character& who = party.members[static_cast<size_t>(c.member)];
		if (c.a > 0.f) {
			who.level = static_cast<int>(c.a);
			who.experience = experienceFor(who.level);
			updateMaxima(tables, who);
		}
		changeClass(tables, who, *row);
		who.health = who.healthMax;
		who.mana = who.manaMax;
	}
}

void PartyScript::giveItems(const Tables& tables, Party& party) const {
	for (const Command& c : setup()) {
		if (c.cmd == Cmd::Spell || c.cmd == Cmd::Quick) { // plan magic-normal-spells: known (and set to Z)
			Character& who = party.members[static_cast<size_t>(c.member)];
			if (tables.spell(c.words[1]) == nullptr)
				refuse(c, std::format("no spell '{}' in spells.tsv", c.words[1]));
			else if (!std::ranges::contains(who.spells, c.words[1]))
				who.spells.push_back(c.words[1]);
			if (c.cmd == Cmd::Quick)
				who.quickSpell = c.words[1];
			continue;
		}
		if (c.cmd == Cmd::Reputation) { // plan reputation
			if (tables.faction(c.word) == nullptr)
				refuse(c, std::format("no faction '{}' in factions.tsv", c.word));
			else
				party.standing[c.word].points = static_cast<int>(c.a);
			continue;
		}
		if (c.cmd == Cmd::Path) { // plan path-choice: as the oath, the reputations too
			if (choosePath(tables, party, c.word == "pagan" ? Path::Dark : Path::Light).empty())
				refuse(c, "the party has a path already");
			continue;
		}
		if (c.cmd == Cmd::Without) { // as --without (plan kernave-duke: the steward without the duke's letter)
			if (tables.item(c.word) == nullptr)
				refuse(c, std::format("no item '{}' in items/", c.word));
			else
				takeAway(party, c.word);
			continue;
		}
		if (c.cmd != Cmd::Give && c.cmd != Cmd::Wear)
			continue;
		std::string why;
		const std::optional<Item> item = parseItem(tables, c.words[1], why);
		if (c.cmd == Cmd::Wear) { // onto the doll by the equip rule (plan inventory-screen)
			Character& who = party.members[static_cast<size_t>(c.member)];
			const int position = item ? dollPositionFor(tables, who, *tables.item(item->id)) : -1;
			const EquipCheck check = item && position >= 0 ? equip(tables, who, *item, position) : EquipCheck::NotWorn;
			if (check != EquipCheck::Ok)
				refuse(c, item ? "cannot be worn (no slot, the skill missing or the slot taken)" : why);
			continue;
		}
		InventoryGrid& grid = party.members[static_cast<size_t>(c.member)].inventory;
		const ItemCells cells = item ? itemCellsOf(*tables.item(item->id), MEDIA_DIR) : ItemCells{};
		const std::optional<std::pair<int, int>> at = item ? grid.freeCell(cells) : std::nullopt;
		if (item && at && grid.place(*item, at->first, at->second, cells))
			continue;
		refuse(c, item ? "no room in the grid" : why);
	}
}

void PartyScript::grantAwards(
	const Tables& data,
	const PartyTables& tables,
	const std::map<std::string, Talk>& talk,
	Party& party
) const {
	for (const Command& c : setup()) {
		if (c.cmd == Cmd::Gold)
			party.gold = static_cast<int>(c.a);
		if (c.cmd == Cmd::Health) // plan hirelings: hurt from the start
			party.members[static_cast<size_t>(c.member)].health = static_cast<int>(c.a);
		if (c.cmd == Cmd::Mana) // plan alchemy-grey
			party.members[static_cast<size_t>(c.member)].mana = static_cast<int>(c.a);
		if (c.cmd == Cmd::Food)
			party.food = static_cast<int>(c.a);
		if (c.cmd == Cmd::Hire || c.cmd == Cmd::Follow) { // plan hirelings: with the party, no fee
			const auto words = talk.find(c.word);
			const HirelingRow* row = words != talk.end() ? tables.hireling(words->second.hire) : nullptr;
			if (data.npc(c.word) == nullptr || (c.cmd == Cmd::Hire && row == nullptr))
				refuse(c, "nobody to take along");
			else if (c.cmd == Cmd::Follow)
				follow(party, c.word);
			else if (party.hirelings.size() < HIRELING_SLOTS)
				party.hirelings.push_back({c.word, row->id});
		}
		if (c.cmd == Cmd::Keeper) { // plan fort-buildings: won for the fort, no price
			const NpcRow* who = data.npc(c.word);
			const auto words = who != nullptr ? talk.find(who->talk) : talk.end();
			const auto keeps = [](const Topic& t) { return !t.keeps.empty(); };
			if (words == talk.end() || std::ranges::none_of(words->second.topics, keeps))
				refuse(c, "nobody who would keep a building of the fort");
			else
				winKeeper(tables, party, *std::ranges::find_if(words->second.topics, keeps), c.word);
		}
		if (c.cmd == Cmd::Know) {
			if (tables.knowledgeRow(c.word) == nullptr)
				refuse(c, std::format("no knowledge '{}' in knowledge.tsv", c.word));
			else
				for (int m = 0; m < PARTY_SIZE; m++) // every member (plan knowledge-per-person)
					grant(tables, party, m, c.word);
		}
		if (c.cmd == Cmd::Forget) { // plan foraging-knowledge: a party without a herbalist's knowledge
			if (tables.knowledgeRow(c.word) == nullptr)
				refuse(c, std::format("no knowledge '{}' in knowledge.tsv", c.word));
			else
				for (Character& m : party.members)
					std::erase(m.awards, c.word);
		}
		if (c.cmd == Cmd::Quest) { // plan village-quests: given
			if (tables.quest(c.word) == nullptr)
				refuse(c, std::format("no quest '{}' in quests.tsv", c.word));
			else {
				party.quests[c.word].given = true;
				if (c.member == 2) // plan promotion-quests: a kill goal met, its reward to fetch
					party.quests[c.word].met = true;
				if (c.member == 1) // plan travel-locks
					party.quests[c.word].met = party.quests[c.word].done = true;
			}
		}
		if (c.cmd != Cmd::Award)
			continue;
		if (tables.award(c.words[1]) == nullptr)
			refuse(c, std::format("no award '{}' in awards.tsv", c.words[1]));
		else
			grant(tables, party, c.member, c.words[1]);
	}
	reachTurns(tables, party); // plan saturn-signs: the quests done make their turns
}

void PartyScript::giveSkills(const PartyTables& tables, Party& party) const {
	for (const Command& c : setup()) {
		if (c.cmd != Cmd::Skill)
			continue;
		const auto* const skill = std::ranges::find(SKILL_NAMES, std::string_view(c.words[1]));
		const auto* const rank = std::ranges::find(RANK_NAMES, std::string_view(c.words[2]));
		int level = 0; // none given: the rank's
		const bool given = c.words.size() > 3;
		if (given)
			std::from_chars(c.words[3].data(), c.words[3].data() + c.words[3].size(), level);
		if ((given && level < 1) || skill == SKILL_NAMES.begin() || skill == SKILL_NAMES.end() ||
			rank == RANK_NAMES.end()) {
			refuse(c, "no such skill, rank or level");
			continue;
		}
		Character& who = party.members[static_cast<size_t>(c.member)];
		const auto s = static_cast<Skill>(skill - SKILL_NAMES.begin());
		giveSkill(tables, who, s, static_cast<Rank>(rank - RANK_NAMES.begin()));
		if (given)
			who.skills[std::to_underlying(s)].level = level;
	}
}
