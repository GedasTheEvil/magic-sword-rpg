#include "talk_options.h"

#include "knowledge.h"
#include "quests.h"
#include "skill_teachers.h"
#include "training.h"
#include "../core/paths.h"
#include <algorithm>
#include <format>

TalkAccess talkAccess(const Talker& talker, const Party& party) {
	if (!understands(party, *talker.person))
		return TalkAccess::Foreign;
	if (talker.shop != nullptr && !admits(*talker.shop, party))
		return TalkAccess::Barred;
	return TalkAccess::Open;
}

Tongue tongueOf(TalkAccess access) { return access == TalkAccess::Foreign ? Tongue::Foreign : Tongue::Shared; }

bool holds(const TalkNeed& need, const Party& party) {
	if (need.kind == TalkNeed::Kind::Item)
		return carries(party, need.id);
	const auto it = party.quests.find(need.id);
	if (it == party.quests.end())
		return false;
	return need.kind == TalkNeed::Kind::QuestDone ? it->second.done : it->second.given;
}

bool holds(const std::vector<TalkNeed>& needs, const Party& party) {
	return std::ranges::all_of(needs, [&](const TalkNeed& n) { return holds(n, party); });
}

bool admitted(const Talk* talk, const Party& party) {
	return talk == nullptr || talk->admits.empty() ||
		   std::ranges::any_of(talk->admits, [&](const std::vector<TalkNeed>& way) { return holds(way, party); });
}

std::string talkGreeting(const Talker& talker, const Party& party, const PartyTables& tables, unsigned pick) {
	switch (talkAccess(talker, party)) {
	case TalkAccess::Foreign:
		return notUnderstood(tables, *talker.person);
	case TalkAccess::Barred:
		return "Members only.";
	case TalkAccess::Open:
		break;
	}
	const Talk* talk = talker.talk;
	if (talk == nullptr)
		return "...";
	const auto gated = std::ranges::find_if(talk->gated, [&](const GatedGreeting& g) { return holds(g.needs, party); });
	std::string said = gated != talk->gated.end() ? gated->text : talk->greet(pick);
	for (const Teaching& t : talk->teaches)
		said += "\n" + learnOffer(tables, t.id);
	if (talk->trains > 0)
		said += "\n" + trainOffer(talk->trains);
	return said;
}

namespace {

// Whether the shop's page has a tile: it sells, buys or identifies.
bool hasShopPage(const ShopRow& shop) { return trades(shop) || shop.identify > 0; }

} // namespace

std::vector<TalkOption> talkOptions(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int selected
) {
	using Kind = TalkOption::Kind;
	std::vector<TalkOption> options;
	const TalkAccess access = talkAccess(talker, party);
	if (talker.talk != nullptr && access != TalkAccess::Barred) {
		if (access == TalkAccess::Open) {
			for (const Topic& t : talker.talk->topics)
				if (holds(t.needs, party))
					options.push_back({Kind::Topic, t.id, t.title});
			for (const QuestRow* q : questsOf(partyTables, party, talker.person->id))
				options.push_back({Kind::Quest, q->id, q->title});
			for (const Teaching& t : talker.talk->teaches)
				options.push_back({Kind::Learn, t.id, learnTitle(partyTables, t.id)});
			const Character& learner = party.members[static_cast<size_t>(std::clamp(selected, 0, PARTY_SIZE - 1))];
			for (const Skill s : skillsOffered(partyTables, learner, skillsTaught(tables, talker.talk, talker.shop)))
				options.push_back(
					{Kind::Skill, SKILL_NAMES[static_cast<size_t>(s)], learnSkillTitle(partyTables, learner, s)}
				);
			if (talker.talk->trains > 0)
				options.push_back({Kind::Train, {}, TRAIN_TITLE});
		}
		if (talker.shop != nullptr && hasShopPage(*talker.shop))
			options.push_back({Kind::Trade, {}, "Trade"});
		if (talker.shop != nullptr && talker.shop->meal > 0)
			options.push_back({Kind::Food, {}, foodTitle(*talker.shop, party)});
	}
	options.push_back({Kind::Leave, {}, "Leave"});
	return options;
}

TalkAct
act(const TalkOption& option,
	const Talker& talker,
	Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int selected,
	const std::function<ItemCells(const ItemRow&)>& cells) {
	using Then = TalkAct::Then;
	switch (option.kind) {
	case TalkOption::Kind::Topic: {
		const Topic* topic = talker.talk != nullptr ? talker.talk->topic(option.id) : nullptr;
		return topic != nullptr ? TalkAct{Then::Show, topic->text, {}} : TalkAct{};
	}
	case TalkOption::Kind::Quest: {
		const QuestRow* quest = partyTables.quest(option.id);
		if (quest == nullptr)
			return {};
		const QuestTalk q = talkQuest(tables, partyTables, party, selected, *quest, cells); // plan village-quests
		return {Then::Show, q.said, q.message};
	}
	case TalkOption::Kind::Learn: { // plan knowledge-per-person: the selected one learns
		const LearnCheck check = learn(partyTables, party, selected, option.id);
		return {Then::Stay, {}, learnText(partyTables, party, selected, option.id, check)};
	}
	case TalkOption::Kind::Skill: { // plan skill-teachers: the selected one learns
		const auto skill = static_cast<Skill>(std::ranges::find(SKILL_NAMES, option.id) - SKILL_NAMES.begin());
		return {Then::Stay, {}, learnSkill(tables, partyTables, party, selected, skill, talker.shop).message};
	}
	case TalkOption::Kind::Train: { // plan training-hall: the selected one trains
		const int max = talker.talk != nullptr ? talker.talk->trains : 0;
		const TrainCheck check = trainLevel(tables, partyTables, party, selected, max);
		return {Then::Stay, {}, trainText(party, selected, check)};
	}
	case TalkOption::Kind::Trade:
		return {Then::Trade, {}, {}};
	case TalkOption::Kind::Food:
		return talker.shop != nullptr ? TalkAct{Then::Stay, {}, buyFood(*talker.shop, party).message} : TalkAct{};
	case TalkOption::Kind::Leave:
		break;
	}
	return {Then::Leave, {}, {}};
}

void checkTalkNeeds(
	const PartyTables& partyTables,
	const Tables& tables,
	const std::map<std::string, Talk>& talk,
	const std::string& talkDir,
	std::vector<std::string>& errors
) {
	for (const auto& [id, t] : talk) {
		const auto check = [&](const std::vector<TalkNeed>& needs) {
			for (const TalkNeed& n : needs) {
				const bool item = n.kind == TalkNeed::Kind::Item;
				if (item ? tables.item(n.id) != nullptr : partyTables.quest(n.id) != nullptr)
					continue;
				errors.push_back(
					std::format(
						"{}:{}: needs: no {} '{}' in {}",
						Paths::find(talkDir, id + ".txt"),
						n.line,
						item ? "item" : "quest",
						n.id,
						item ? "items/" : "quests.tsv"
					)
				);
			}
		};
		for (const Topic& topic : t.topics)
			check(topic.needs);
		for (const GatedGreeting& g : t.gated)
			check(g.needs);
		for (const std::vector<TalkNeed>& way : t.admits)
			check(way);
	}
}
