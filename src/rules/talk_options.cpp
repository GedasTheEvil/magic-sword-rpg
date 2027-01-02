#include "talk_options.h"

#include "afflictions.h"
#include "bathhouse.h"
#include "builders.h"
#include "fort.h"
#include "fort_page.h"
#include "hirelings.h"
#include "knowledge.h"
#include "lesson_prices.h"
#include "quests.h"
#include "rank_trainers.h"
#include "reputation.h"
#include "rest.h"
#include "skill_teachers.h"
#include "temple.h"
#include "training.h"
#include "travel.h"
#include "../core/paths.h"
#include "../world/game_time.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "party_tables.h"
#include "quest_row.h"
#include "shop_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <format>
#include <string_view>
#include <utility>

const BuildingRow* servicesOf(const Tables& tables, const BuildingRow* building, const NpcRow& person) {
	if (building == nullptr)
		return nullptr;
	const auto first = std::ranges::find(tables.npcs, building->id, &NpcRow::building);
	return first == tables.npcs.end() || first->id == person.id ? building : nullptr;
}

TalkAccess talkAccess(const Talker& talker, const Party& party) {
	if (!understands(party, *talker.person))
		return TalkAccess::Foreign;
	if (talker.shop != nullptr && !admits(*talker.shop, party))
		return TalkAccess::Barred;
	return TalkAccess::Open;
}

Tongue tongueOf(TalkAccess access) { return access == TalkAccess::Foreign ? Tongue::Foreign : Tongue::Shared; }

PriceTerms dealTerms(const Talker& keeper, const Party& party, int member) {
	return priceTerms(
		party.members[static_cast<size_t>(member)],
		tongueOf(talkAccess(keeper, party)),
		reputationPrice(party, keeper.faction)
	);
}

bool holds(const TalkNeed& need, const Party& party) {
	if (need.kind == TalkNeed::Kind::Item)
		return carries(party, need.id);
	if (need.kind == TalkNeed::Kind::Follower) // plan hirelings
		return follows(party, need.id);
	if (need.kind == TalkNeed::Kind::Away) // plan fort-church
		return away(party, need.id);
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

namespace {

// What the lessons here cost by (plan lesson-prices): the land's faction and its tax.
LessonTerms lessonTerms(const Talker& talker, const Party& party) {
	return {reputation(party, talker.faction), talker.tax};
}

} // namespace

std::string
talkGreeting(const Talker& talker, const Party& party, const PartyTables& tables, unsigned pick, int selected) {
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
		said += "\n" +
				learnOffer(tables, party, std::clamp(selected, 0, PARTY_SIZE - 1), t.id, lessonTerms(talker, party));
	if (talk->trains > 0)
		said += "\n" + trainOffer(talk->trains);
	if (const HirelingRow* work = tables.hireling(talk->hire)) // plan hirelings
		said += "\n" + hireOffer(*work);
	return said;
}

bool greetsFirst(const Talker& talker, const Party& party) {
	return talkAccess(talker, party) != TalkAccess::Open || (talker.talk != nullptr && !talker.talk->gated.empty());
}

namespace {

// Whether the shop's page has a tile: it sells, buys or identifies.
bool hasShopPage(const ShopRow& shop) { return trades(shop) || shop.identify > 0; }

// A tile that takes gold on the click (plan talk-tile-icons); `title` ends in its price when `payable` or `goldShort`.
TalkOption paidTile(TalkOption::Kind kind, std::string id, std::string title, bool payable, bool goldShort) {
	TalkOption tile{kind, std::move(id), std::move(title)};
	tile.icon = payable || goldShort ? TalkOption::Icon::Coin : TalkOption::Icon::None;
	tile.enabled = payable;
	if (goldShort)
		tile.redFrom = tile.title.rfind(' ') + 1;
	return tile;
}

// A herb woman's Cure (plan party-conditions), a church's and a temple's Heal and Donate (plan church-temple), a
// bathhouse's steam bath (plan pirtis).
void addServices(std::vector<TalkOption>& options, const BuildingRow& building, const Party& party) {
	if (building.cure > 0 && needsCure(party)) {
		const bool payable = party.gold >= building.cure;
		std::string title = std::format("Cure the party for {}", building.cure);
		options.push_back(paidTile(TalkOption::Kind::Cure, {}, std::move(title), payable, !payable));
	}
	if (building.heal > 0) {
		const HealCheck check = canHeal(party, building.heal);
		options.push_back(paidTile(
			TalkOption::Kind::Heal,
			{},
			healTitle(building.heal, check),
			check == HealCheck::Ok,
			check == HealCheck::Gold
		));
	}
	if (building.donate > 0) {
		const bool payable = party.gold >= building.donate;
		options.push_back(paidTile(TalkOption::Kind::Donate, {}, donateTitle(building.donate), payable, !payable));
	}
	if (building.steam > 0) {
		const SteamCheck check = canSteam(party, building.steam);
		options.push_back(paidTile(
			TalkOption::Kind::Steam,
			{},
			steamTitle(building.steam, check),
			check == SteamCheck::Ok,
			check == SteamCheck::Gold
		));
	}
}

// A topic's tile; one with a price as a paid tile (plan fort-church).
TalkOption topicTile(const Party& party, const Topic& t) {
	if (t.price == 0)
		return {TalkOption::Kind::Topic, t.id, t.title};
	const bool payable = party.gold >= t.price;
	return paidTile(TalkOption::Kind::Topic, t.id, std::format("{} for {}", t.title, t.price), payable, !payable);
}

TalkOption
learnTile(const PartyTables& tables, const Party& party, int member, const std::string& id, const Talker& talker) {
	const LessonTerms terms = lessonTerms(talker, party);
	const LearnCheck check = canLearn(tables, party, member, id, terms);
	return paidTile(
		TalkOption::Kind::Learn,
		id,
		learnTitle(tables, party, member, id, check, terms),
		check == LearnCheck::Ok,
		check == LearnCheck::Gold
	);
}

TalkOption skillTile(const PartyTables& tables, const Party& party, int member, Skill skill, const Talker& talker) {
	const LessonTerms terms = lessonTerms(talker, party);
	const SkillLearnCheck check = canLearnSkill(tables, party, member, skill, talker.shop, terms);
	return paidTile(
		TalkOption::Kind::Skill,
		SKILL_NAMES[static_cast<size_t>(skill)],
		learnSkillTitle(tables, party.members[static_cast<size_t>(member)], skill, check, terms),
		check == SkillLearnCheck::Ok,
		check == SkillLearnCheck::Gold
	);
}

TalkOption
rankTile(const PartyTables& tables, const Party& party, int member, const RankTeaching& lesson, const ShopRow* shop) {
	const RankLearnCheck check = canLearnRank(tables, party, member, lesson, shop);
	return paidTile(
		TalkOption::Kind::Rank,
		rankId(lesson),
		learnRankTitle(tables, party.members[static_cast<size_t>(member)], lesson, check),
		check == RankLearnCheck::Ok,
		check == RankLearnCheck::Gold
	);
}

TalkOption trainTile(const Party& party, int member, int maxLevel) {
	const TrainCheck check = canTrainLevel(party, member, maxLevel);
	return paidTile(
		TalkOption::Kind::Train,
		{},
		trainTitle(party, member, maxLevel, check),
		check == TrainCheck::Ok,
		check == TrainCheck::Gold
	);
}

TalkOption hireTile(const Party& party, const HirelingRow& work) {
	const HireCheck check = canHire(party, work);
	return paidTile(
		TalkOption::Kind::Hire,
		work.id,
		hireTitle(work, check),
		check == HireCheck::Ok,
		check == HireCheck::Gold
	);
}

// Their quests, the finished ones or the others.
void addQuests(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const PartyTables& partyTables,
	bool done
) {
	// Plan fort-steward: a follower asks for what is to be done on a map once the party is there (followerQuest).
	const bool along = follows(party, talker.person->id);
	const auto waitsForMap = [&](const QuestRow& q) {
		return along && !q.goal.map.empty() && q.goal.map != talker.map && questStep(party, q) == QuestStep::Offer;
	};
	for (const QuestRow* q : questsOf(partyTables, party, talker.person->id))
		if (questDone(party, q->id) == done && !waitsForMap(*q))
			options.push_back({TalkOption::Kind::Quest, q->id, q->title, TalkOption::Icon::Quest});
}

// The month's bounty (plan monthly-bounties), among the quests to do, or paid among the finished ones.
void addBounty(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	bool paid
) {
	const std::string& region = talker.talk->bounty.region;
	const Bounty* bounty = region.empty() ? nullptr : bountyOf(party, region);
	if (bounty == nullptr || (bounty->step == BountyStep::Paid) != paid)
		return;
	if (std::string title = bountyTitle(tables, *bounty); !title.empty())
		options.push_back({TalkOption::Kind::Bounty, region, std::move(title), TalkOption::Icon::Quest});
}

// The shop's: Buy food, a room (plan tavern-bed), Trade.
void addTrade(std::vector<TalkOption>& options, const ShopRow& shop, const Party& party) {
	if (shop.fillPrice > 0) {
		const bool wanted = daysMissing(shop, party) > 0; // plan tavern-food-days
		const bool payable = party.gold >= foodPrice(shop, party);
		TalkOption tile =
			paidTile(TalkOption::Kind::Food, {}, foodTitle(shop, party), wanted && payable, wanted && !payable);
		if (wanted && !payable)
			tile.redFrom = tile.title.rfind(" for ") + 5; // "3 coins"
		options.push_back(std::move(tile));
	}
	if (shop.bed > 0) {
		const bool payable = party.gold >= shop.bed;
		options.push_back(paidTile(TalkOption::Kind::Bed, {}, bedTitle(shop), payable, !payable));
	}
	if (hasShopPage(shop))
		options.push_back({TalkOption::Kind::Trade, {}, "Trade"});
}

// What the talk file has `member` pay for: a level, ranks, a guild's membership; then Hire (plan hirelings).
void addPaidLessons(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const PartyTables& partyTables,
	int member
) {
	const Talk& talk = *talker.talk;
	if (talk.trains > 0) {
		options.push_back(trainTile(party, member, talk.trains));
		if (const std::optional<PartyTraining> t = partyTraining(party, talk.trains)) { // plan travel-training-heal
			const bool payable = party.gold >= t->price;
			options.push_back(paidTile(TalkOption::Kind::TrainParty, {}, trainPartyTitle(*t), payable, !payable));
		}
	}
	for (const RankTeaching& r : ranksOffered(partyTables, party.members[static_cast<size_t>(member)], &talk))
		options.push_back(rankTile(partyTables, party, member, r, talker.shop));
	for (const Teaching& t : talk.teaches)
		if (isGuild(partyTables, t.id))
			options.push_back(learnTile(partyTables, party, member, t.id, talker));
	if (const HirelingRow* work = partyTables.hireling(talk.hire);
		work != nullptr && !leftForFort(party, talker.person->id))
		options.push_back(hireTile(party, *work));
}

// Whether "Learn skills" shows: they teach a skill, or a knowledge that is no membership.
bool teachesSkills(const Talker& talker, const Tables& tables, const PartyTables& partyTables) {
	return std::ranges::any_of(talker.talk->teaches, [&](const Teaching& t) { return !isGuild(partyTables, t.id); }) ||
		   !skillsTaught(tables, talker.talk, talker.shop).empty();
}

// The Learn menu's lessons: what `member` does not have yet and their class can learn.
void addLessons(
	std::vector<TalkOption>& options,
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int member
) {
	const Character& learner = party.members[static_cast<size_t>(member)];
	for (const Teaching& t : talker.talk->teaches)
		if (!isGuild(partyTables, t.id) && !knows(learner, t.id))
			options.push_back(learnTile(partyTables, party, member, t.id, talker));
	for (const Skill s : skillsOffered(partyTables, learner, skillsTaught(tables, talker.talk, talker.shop)))
		if (learner.skill(s).level == 0)
			options.push_back(skillTile(partyTables, party, member, s, talker));
}

} // namespace

std::vector<TalkOption> talkOptions(
	const Talker& talker,
	const Party& party,
	const Tables& tables,
	const PartyTables& partyTables,
	int selected,
	TalkMenu menu
) {
	using Kind = TalkOption::Kind;
	std::vector<TalkOption> options;
	const TalkAccess access = talkAccess(talker, party);
	const bool open = talker.talk != nullptr && access == TalkAccess::Open;
	const int member = std::clamp(selected, 0, PARTY_SIZE - 1);
	if (menu == TalkMenu::Learn) {
		if (open)
			addLessons(options, talker, party, tables, partyTables, member);
		options.push_back({Kind::Back, {}, "Back"});
	} else if (isFortMenu(menu)) { // plan fort-buildings
		if (open)
			options = fortOptions(talker, party, tables, partyTables, menu);
		options.push_back({Kind::Back, {}, "Back"});
	} else if (talker.talk != nullptr && access != TalkAccess::Barred) {
		if (talker.shop != nullptr)
			addTrade(options, *talker.shop, party);
		if (talker.building != nullptr)
			addServices(options, *talker.building, party);
		if (open) {
			addPaidLessons(options, talker, party, partyTables, member);
			addSteward(options, talker, party, partyTables);
			if (teachesSkills(talker, tables, partyTables))
				options.push_back({Kind::LearnMenu, {}, "Learn skills"});
			addQuests(options, talker, party, partyTables, false);
			addBounty(options, talker, party, tables, false);
			addQuests(options, talker, party, partyTables, true); // nothing left to do there
			addBounty(options, talker, party, tables, true);
			for (const Topic& t : talker.talk->topics)
				if (holds(t.needs, party) && (t.follow.empty() || mayJoin(partyTables, party, t.follow)) &&
					(t.keeps.empty() || canKeep(party, t)))
					options.push_back(topicTile(party, t));
		}
	}
	options.push_back({Kind::Leave, {}, "Leave"});
	return options;
}

void addCoach(std::vector<TalkOption>& options, TalkOption coach) {
	using Kind = TalkOption::Kind;
	const auto after = std::ranges::find_if(options, [](const TalkOption& o) {
		return o.kind == Kind::LearnMenu || o.kind == Kind::Quest || o.kind == Kind::Bounty || o.kind == Kind::Topic ||
			   o.kind == Kind::Leave;
	});
	options.insert(after, std::move(coach));
}

TalkOption coachOption(const CoachRoute& route, const std::string& place, const Party& party) {
	const bool payable = party.gold >= route.gold;
	TalkOption tile = paidTile(TalkOption::Kind::Coach, route.stable, coachTitle(route, place), payable, !payable);
	if (!payable)
		tile.redFrom = tile.title.rfind(", ") + 2; // "30 gold"
	return tile;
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
	if (!option.enabled)
		return {};
	switch (option.kind) {
	case TalkOption::Kind::Topic: {
		const Topic* topic = talker.talk != nullptr ? talker.talk->topic(option.id) : nullptr;
		if (topic == nullptr)
			return {};
		std::string message;
		if (!topic->follow.empty()) { // plan hirelings
			follow(party, topic->follow);
			const NpcRow* who = tables.npc(topic->follow);
			message = (who != nullptr ? who->name : topic->follow) + " joins the party";
		}
		if (topic->price > 0) { // plan fort-church
			party.gold -= topic->price;
			message += std::format("{}{} gold", message.empty() ? "" : " for ", topic->price);
		}
		if (!topic->takes.empty()) // plan fort-buildings
			takeFromGrids(party, topic->takes, 1);
		if (!topic->keeps.empty()) {
			winKeeper(partyTables, party, *topic, talker.person->id);
			message += (message.empty() ? "" : ": ") + talker.person->name + " leaves for the fort";
		}
		if (!topic->stays.empty())
			stay(party, topic->stays, talker.map, topic->stayX, topic->stayZ);
		return {Then::Show, topic->text, message};
	}
	case TalkOption::Kind::Quest: {
		const QuestRow* quest = partyTables.quest(option.id);
		if (quest == nullptr)
			return {};
		const QuestTalk q = talkQuest(tables, partyTables, party, selected, *quest, cells, talker.faction);
		return {Then::Show, q.said, q.message};
	}
	case TalkOption::Kind::Bounty: { // plan monthly-bounties
		if (talker.talk == nullptr)
			return {};
		GameTime clock;
		clock.minutes = talker.now;
		const BountyTalk b = talkBounty(tables, party, *talker.talk, clock.day(), talker.bountyPlace);
		return {Then::Show, b.said, b.message};
	}
	case TalkOption::Kind::Learn: { // plan knowledge-per-person: the selected one learns
		const LessonTerms terms = lessonTerms(talker, party);
		const LearnCheck check = learn(partyTables, party, selected, option.id, terms);
		return {Then::Stay, {}, learnText(partyTables, party, selected, option.id, check, terms)};
	}
	case TalkOption::Kind::Skill: { // plan skill-teachers: the selected one learns
		const auto skill = static_cast<Skill>(std::ranges::find(SKILL_NAMES, option.id) - SKILL_NAMES.begin());
		const LessonTerms terms = lessonTerms(talker, party);
		return {Then::Stay, {}, learnSkill(tables, partyTables, party, selected, skill, talker.shop, terms).message};
	}
	case TalkOption::Kind::Rank: { // plan rank-trainers: the selected one learns
		if (talker.talk == nullptr)
			return {};
		const auto lesson = std::ranges::find(talker.talk->ranks, option.id, rankId);
		if (lesson == talker.talk->ranks.end())
			return {};
		return {Then::Stay, {}, learnRank(tables, partyTables, party, selected, *lesson, talker.shop).message};
	}
	case TalkOption::Kind::Train: { // plan training-hall: the selected one trains
		const int max = talker.talk != nullptr ? talker.talk->trains : 0;
		const TrainCheck check = trainLevel(tables, partyTables, party, selected, max);
		TalkAct done{Then::Stay, {}, trainText(party, selected, check)};
		if (check == TrainCheck::Ok) { // the level the character had before it (plan travel-training-heal)
			done.minutes = trainingDays(party.members[static_cast<size_t>(selected)].level - 1) * MINUTES_PER_DAY;
			done.rests = true;
		}
		return done;
	}
	case TalkOption::Kind::TrainParty: { // plan travel-training-heal: all side by side
		const int max = talker.talk != nullptr ? talker.talk->trains : 0;
		const std::optional<PartyTraining> t = trainParty(tables, partyTables, party, max);
		if (!t)
			return {};
		TalkAct done{Then::Stay, {}, trainPartyText(*t)};
		done.minutes = t->days * MINUTES_PER_DAY;
		done.rests = true;
		return done;
	}
	case TalkOption::Kind::Cure: // plan party-conditions
		if (talker.building == nullptr || !cureParty(party, talker.building->cure))
			return {};
		return {
			Then::Stay,
			{},
			std::format("{} cures the party for {} gold", talker.person->name, talker.building->cure)
		};
	case TalkOption::Kind::Heal: // plan church-temple
		if (talker.building == nullptr || healParty(party, talker.building->heal) != HealCheck::Ok)
			return {};
		return {Then::Stay, {}, std::format("The party is healed for {} gold", talker.building->heal)};
	case TalkOption::Kind::Donate: {
		if (talker.building == nullptr || !donate(party, talker.building->donate))
			return {};
		const std::string better = donated(tables, party, talker.faction, talker.now); // plan reputation
		return {
			Then::Stay,
			{},
			better.empty() ? std::format("{} thanks you for the {} gold", talker.person->name, talker.building->donate)
						   : better
		};
	}
	case TalkOption::Kind::Steam: // plan pirtis
		if (talker.building == nullptr || steamParty(party, talker.building->steam) != SteamCheck::Ok)
			return {};
		return {
			Then::Stay,
			{},
			std::format("The party leaves the steam rested, the bath cost {} gold", talker.building->steam),
			STEAM_MINUTES
		};
	case TalkOption::Kind::Hire: { // plan hirelings: they come along at once
		const HirelingRow* work = partyTables.hireling(option.id);
		if (work == nullptr || hire(partyTables, party, talker.person->id, *work) != HireCheck::Ok)
			return {};
		return {Then::Leave, {}, std::format("{} joins the party for {} gold", talker.person->name, work->fee)};
	}
	case TalkOption::Kind::Trade:
		if (talker.shop != nullptr)
			restock(party, *talker.shop, talker.now);
		return {Then::Trade, {}, {}};
	case TalkOption::Kind::Food:
		return talker.shop != nullptr ? TalkAct{Then::Stay, {}, buyFood(*talker.shop, party).message} : TalkAct{};
	case TalkOption::Kind::Bed: { // plan tavern-bed
		const Trade night = talker.shop != nullptr ? rentBed(*talker.shop, party) : Trade{};
		return {Then::Stay, {}, night.message, night.done ? bedMinutes(talker.now) : 0.0};
	}
	case TalkOption::Kind::Coach: // the building's (coachOption), no person's
		return {};
	case TalkOption::Kind::Fort: // plan fort-buildings
	case TalkOption::Kind::Plot:
	case TalkOption::Kind::Order:
	case TalkOption::Kind::AskPullDown:
	case TalkOption::Kind::PullDown:
	case TalkOption::Kind::Taxes:
	case TalkOption::Kind::Storage:
	case TalkOption::Kind::Rest:
		return fortAct(option, talker, party, tables, partyTables);
	case TalkOption::Kind::LearnMenu:
		return {Then::Learn, {}, {}};
	case TalkOption::Kind::Back:
		return {Then::Back, {}, {}};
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
				if (n.kind == TalkNeed::Kind::Follower || n.kind == TalkNeed::Kind::Away) { // plan hirelings
					if (tables.npc(n.id) == nullptr)
						errors.push_back(
							std::format(
								"{}:{}: needs: no person '{}' in npcs.tsv",
								Paths::find(talkDir, id + ".txt"),
								n.line,
								n.id
							)
						);
					continue;
				}
				if (item ? tables.item(n.id) != nullptr : partyTables.questOrTurn(n.id))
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
