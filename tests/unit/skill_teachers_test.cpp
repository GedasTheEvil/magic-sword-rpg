// Skill teachers (plan skill-teachers): the `learn SKILL` line, what a person teaches (their lines, else the skills of
// their shop's stock), the tiles filtered by the class, each refusal, the skill, level, rank and gold after, the
// haggled price. On the shipped tables and talk files.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/skill_teachers.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include "../../src/rules/class_row.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <array>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};
const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> t = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> p = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *t, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return Shipped{*t, *p, talk};
	}();
	return s;
}

Talker talker(const char* id) {
	const NpcRow* row = shipped().tables.npc(id);
	REQUIRE(row != nullptr);
	return {row, &shipped().talk.at(row->talk), shopOf(shipped().party, id)};
}

std::vector<TalkOption> options(const char* id, const Party& p, int selected) {
	return talkOptions(talker(id), p, shipped().tables, shipped().party, selected, TalkMenu::Learn);
}

// The ids of the skill tiles member `selected` sees at `id`'s.
std::vector<std::string> tiles(const char* id, const Party& p, int selected) {
	std::vector<std::string> out;
	for (const TalkOption& o : options(id, p, selected))
		if (o.kind == TalkOption::Kind::Skill)
			out.push_back(o.id);
	return out;
}

// The default party (Darius the Fighter, Rūta the Herbalist, Bruno the Missionary, Eglė the Sorcerer), its misc skills
// forgotten, so what a teacher adds shows.
Party party(int gold) {
	Party p = defaultParty(shipped().party);
	p.gold = gold;
	for (Character& c : p.members) {
		for (const Skill s : {Skill::Meditation, Skill::Merchant, Skill::Mace, Skill::Alchemy, Skill::Bodybuilding})
			c.skills[static_cast<size_t>(s)] = {};
		updateMaxima(shipped().tables, shipped().party, c);
	}
	return p;
}

SkillLesson learnAt(Party& p, int member, Skill skill, const ShopRow* shop = nullptr) {
	return learnSkill(shipped().tables, shipped().party, p, member, skill, shop);
}

using Strings = std::vector<std::string>;

} // namespace

TEST_CASE("skill teachers: a `learn SKILL` line; a bad or repeated one is an error") {
	MapErrors errors("t.txt");
	const Talk t = parseTalk("greeting\nHi.\n\nlearn mace\nlearn identify_item\n", errors);
	CHECK(errors.all().empty());
	REQUIRE(t.skills.size() == 2);
	CHECK(t.skills[0].skill == Skill::Mace);
	CHECK(t.skills[1].skill == Skill::IdentifyItem);
	CHECK(t.skills[1].line == 5);

	MapErrors bad("t.txt");
	parseTalk("greeting\nHi.\nlearn\nlearn sorcery\nlearn mace\nlearn mace\n", bad);
	CHECK(bad.all().size() == 3);
}

TEST_CASE("skill teachers: a shop without `learn` lines teaches the skills of its stock, each once") {
	ShopRow shop;
	shop.stock = {{"dagger", 1}, {"hunting_knife", 2}, {"iron_helm", 1}, {"leather_armour", 1}, {"round_shield", 1}};
	Talk silent;
	const std::vector<Skill> stock = {Skill::Dagger, Skill::LightArmour, Skill::Shield};
	CHECK(skillsTaught(shipped().tables, &silent, &shop) == stock);
	CHECK(skillsTaught(shipped().tables, nullptr, &shop) == stock);
	silent.skills = {{Skill::Repair, 1}}; // the talk file says otherwise
	CHECK(skillsTaught(shipped().tables, &silent, &shop) == std::vector<Skill>{Skill::Repair});
	CHECK(skillsTaught(shipped().tables, nullptr, nullptr).empty());
}

TEST_CASE("skill teachers: Laumkiemis's, a tile per skill the selected one's class can learn") {
	Party p = party(1000);
	CHECK(tiles("tautvydas", p, 0) == Strings{"mace", "dagger"}); // not all he sells (the user, 2026-12-21)
	CHECK(tiles("tautvydas", p, 3).empty()); // a Sorcerer learns no mace, and knows Dagger (plan building-screen)
	CHECK(tiles("zieda", p, 0).empty()); // a Fighter brews nothing
	CHECK(tiles("zieda", p, 3) == Strings{"alchemy"});
	CHECK(tiles("eitvilas", p, 0) == Strings{"perception", "identify_monster", "bow"});
	CHECK(tiles("rimgaile", p, 0) == Strings{"disarm_traps"});
	CHECK(tiles("rimgaile", p, 1).empty());
	CHECK(tiles("gedgaudas", p, 0) == Strings{"armsmaster", "bodybuilding"}); // a training yard's (plan training-tent)
	CHECK(tiles("gedgaudas", p, 3).empty());

	// A guild: members only, the whole talk; then its school and Meditation, by class.
	CHECK(talkOptions(talker("ugne"), p, shipped().tables, shipped().party, 3).size() == 1);
	p.members[3].awards.emplace_back("guild_fire");
	CHECK(tiles("ugne", p, 3) == Strings{"meditation"}); // fire she knows already
	CHECK(tiles("ugne", p, 0).empty());
	CHECK(tiles("ugne", p, 2) == Strings{"meditation"});
	const std::vector<TalkOption> shown = options("ugne", p, 3);
	const auto tile = std::ranges::find(shown, std::string("meditation"), &TalkOption::id);
	REQUIRE(tile != shown.end());
	CHECK(tile->title == "Learn Meditation for 500");
}

TEST_CASE("skill teachers: learning takes the gold and gives the skill at level 1, normal; the maxima follow") {
	Party p = party(550);
	Character& egle = p.members[3];
	const int manaMax = egle.manaMax, mana = egle.mana, points = egle.skillPoints;
	const TalkAct done = act(
		{TalkOption::Kind::Skill, "meditation", {}},
		{shipped().tables.npc("ugne"), &shipped().talk.at("ugne"), nullptr},
		p,
		shipped().tables,
		shipped().party,
		3,
		[](const ItemRow&) { return ItemCells{}; }
	);
	CHECK(done.then == TalkAct::Then::Stay);
	CHECK(done.message == egle.name + " learns Meditation for 500 gold");
	CHECK(egle.skill(Skill::Meditation).level == 1);
	CHECK(egle.skill(Skill::Meditation).rank == Rank::Normal);
	CHECK(p.gold == 50);
	CHECK(egle.skillPoints == points);
	CHECK(egle.manaMax > manaMax);
	CHECK(egle.mana == mana);
}

TEST_CASE("skill teachers: each refusal says why and changes nothing") {
	Party p = party(499);
	const auto refused =
		[&](int member, Skill skill, SkillLearnCheck check, const std::string& says, const ShopRow* shop) {
			const SkillLesson no = learnAt(p, member, skill, shop);
			CHECK(no.check == check);
			CHECK(no.message == says);
			CHECK(p.gold == 499);
		};
	const std::string darius = p.members[0].name, egle = p.members[3].name;
	refused(0, Skill::Mace, SkillLearnCheck::Gold, "Learning Mace costs 500 gold: the party has 499", nullptr);
	CHECK(p.members[0].skill(Skill::Mace).level == 0);
	refused(3, Skill::Fire, SkillLearnCheck::Known, egle + " knows Fire magic already", nullptr);
	refused(0, Skill::Fire, SkillLearnCheck::ClassCannot, darius + " cannot learn Fire magic", nullptr);
	const ShopRow* guild = shopOf(shipped().party, "ugne");
	const std::string stranger = egle + " is not a member of the Guild of Fire";
	refused(3, Skill::Meditation, SkillLearnCheck::NotMember, stranger, guild); // another member let the party in
	refused(-1, Skill::Mace, SkillLearnCheck::NoOne, "No one to teach", nullptr);
	p.members[0].conditions.set(static_cast<size_t>(Condition::Unconscious));
	refused(0, Skill::Mace, SkillLearnCheck::Unable, darius + " cannot learn now", nullptr);
}

TEST_CASE("skill teachers: the learner's own Merchant skill haggles the price, on the tile and from the purse") {
	Party p = party(450);
	p.members[0].skills[static_cast<size_t>(Skill::Merchant)] = {6, Rank::Normal}; // a fifth of the way down to 250
	CHECK(options("tautvydas", p, 0).size() > 2);
	CHECK(learnSkillTitle(shipped().party, p.members[0], Skill::Mace, SkillLearnCheck::Ok) == "Learn Mace for 450");
	CHECK(learnSkillTitle(shipped().party, p.members[2], Skill::Mace, SkillLearnCheck::Ok) == "Learn Mace for 500");
	CHECK(learnAt(p, 0, Skill::Mace).check == SkillLearnCheck::Ok);
	CHECK(p.gold == 0);
}

TEST_CASE(
	"every place that trains levels is a training yard: it teaches armsmaster and bodybuilding (the user, 2026-12-28)"
) {
	int yards = 0;
	for (const auto& [id, talk] : shipped().talk) {
		if (talk.trains == 0)
			continue;
		CAPTURE(id);
		++yards;
		for (const Skill skill : {Skill::Armsmaster, Skill::Bodybuilding})
			CHECK(std::ranges::any_of(talk.skills, [&](const auto& taught) { return taught.skill == skill; }));
	}
	CHECK(yards >= 2); // Gedgaudas, Hartwig
}
