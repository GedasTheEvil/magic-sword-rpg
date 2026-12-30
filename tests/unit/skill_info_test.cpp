// The skill info box (plan skill-info-box): which ranks a character can reach, by its class, its promotions and the
// party's path; the box's parts; the bonus as one sum; its place on the screen. On the shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/dialog_layout.h"
#include "../../src/core/paths.h"
#include "../../src/core/ui_layout.h"
#include "../../src/rules/character.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/skill_info.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/tables.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace {

const PartyTables& P() {
	static const PartyTables tables = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<PartyTables> out = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return *out;
	}();
	return tables;
}

Character of(const char* classId) {
	Character c;
	c.classId = classId;
	return c;
}

using Reach = std::array<RankReach, RANKS>;
constexpr RankReach OPEN = RankReach::Open, LATER = RankReach::Promotion, NEVER = RankReach::Never;

Reach reach(const char* classId, Skill skill, Path path = Path::None) {
	Reach out{};
	for (size_t i = 0; i < out.size(); i++)
		out[i] = rankReach(P(), of(classId), skill, static_cast<Rank>(i), path);
	return out;
}

} // namespace

TEST_CASE("skill-info-box: a rank is open, waits for a promotion (one or two away) or is never reached") {
	CHECK(reach("fighter", Skill::Sword) == Reach{OPEN, OPEN, LATER, LATER});
	CHECK(reach("fighter_champion", Skill::Sword) == Reach{OPEN, OPEN, OPEN, LATER});
	CHECK(reach("fighter_dark", Skill::Sword) == Reach{OPEN, OPEN, OPEN, OPEN});
	CHECK(reach("fighter", Skill::Staff) == Reach{OPEN, OPEN, NEVER, NEVER});
	CHECK(reach("fighter", Skill::Fire) == Reach{NEVER, NEVER, NEVER, NEVER});
	CHECK(reach("fighter_light", Skill::Light) == Reach{OPEN, OPEN, NEVER, NEVER}); // the last tier: nothing later
	CHECK(reach("no_such_class", Skill::Sword) == Reach{NEVER, NEVER, NEVER, NEVER});
}

TEST_CASE("skill-info-box: either path's third tier counts until the party chose one, then that one alone") {
	for (const char* id : {"sorcerer", "sorcerer_elementalist"}) {
		CAPTURE(id);
		CHECK(reach(id, Skill::Light) == Reach{LATER, LATER, LATER, LATER});
		CHECK(reach(id, Skill::Dark) == Reach{LATER, LATER, LATER, LATER});
		CHECK(reach(id, Skill::Light, Path::Light) == Reach{LATER, LATER, LATER, LATER});
		CHECK(reach(id, Skill::Dark, Path::Light) == Reach{NEVER, NEVER, NEVER, NEVER});
		CHECK(reach(id, Skill::Light, Path::Dark) == Reach{NEVER, NEVER, NEVER, NEVER});
	}
	CHECK(reach("fighter", Skill::Spirit, Path::Dark) == Reach{NEVER, NEVER, NEVER, NEVER}); // the Paladin's alone
	CHECK(reach("fighter", Skill::Sword, Path::Dark) == Reach{OPEN, OPEN, LATER, LATER}); // the second tier has no path
}

TEST_CASE("skill-info-box: the name, the description, four ranks in order with MM8's labels") {
	const SkillInfoBox box = skillInfoBox(P(), of("fighter"), Skill::Sword, Path::None);
	CHECK(box.name == "Sword");
	CHECK(box.description == "Fighting with swords, one-handed and two-handed.");
	CHECK(box.ranks[0].label == "Normal");
	CHECK(box.ranks[1].label == "Expert");
	CHECK(box.ranks[2].label == "Master");
	CHECK(box.ranks[3].label == "Grand");
	CHECK(box.ranks[1].text == "Each level takes 2% off the recovery");
	CHECK(box.ranks[1].reach == OPEN);
	CHECK(box.ranks[2].reach == LATER);
}

TEST_CASE("skill-info-box: the bonus is one sum of the class's and the hired help's, no line without one") {
	const auto i = static_cast<size_t>(Skill::Spear);
	const auto bonus = [](const Character& c) { return skillInfoBox(P(), c, Skill::Spear, Path::None).bonus; };
	Character c = of("fighter");
	c.skills[i] = {.level = 4, .rank = Rank::Normal};
	CHECK(bonus(c).empty());
	c.skillBonus[i] = 5;
	CHECK(bonus(c) == "Bonus: +5");
	c.aid[i] = 3;
	CHECK(bonus(c) == "Bonus: +8");
	c.skills[i].level = 0; // not known: the class's does nothing, the helper's does
	CHECK(bonus(c) == "Bonus: +3");
}

TEST_CASE("skill-info-box: every shipped skill says what it is and what each rank does, as lines without a full stop") {
	for (int s = 1; s < SKILLS; s++) {
		const SkillRow& row = P().skill(static_cast<Skill>(s));
		CAPTURE(row.name);
		CHECK(row.text.ends_with('.'));
		for (const char* rank : {"Expert:", "Master:", "Grandmaster:"})
			CHECK_FALSE(row.text.contains(rank));
		for (const std::string& text : row.rankText) {
			CHECK_FALSE(text.empty());
			CHECK_FALSE(text.ends_with('.'));
		}
	}
}

TEST_CASE("skill-info-box: a Learn and a rank tile show the skill's box, another tile none") {
	const Character c = of("fighter");
	const auto info = [&](TalkOption::Kind kind, const char* id) {
		return lessonInfo(P(), c, {kind, id, "a tile"}, Path::None);
	};
	const std::optional<SkillInfoBox> sword = info(TalkOption::Kind::Rank, "sword:master");
	REQUIRE(sword.has_value());
	CHECK(sword->name == "Sword");
	CHECK(sword->ranks[2].reach == LATER);
	const std::optional<SkillInfoBox> axe = info(TalkOption::Kind::Skill, "axe");
	REQUIRE(axe.has_value());
	CHECK(axe->name == "Axe");
	CHECK_FALSE(info(TalkOption::Kind::Topic, "sword").has_value());
	CHECK_FALSE(info(TalkOption::Kind::Skill, "no_such_skill").has_value());
}

TEST_CASE("skill-info-box: the box lies above the party bar, its name over its lines, whatever their height") {
	const ui::Rect above{0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM};
	for (const float textH : {16.f, 40.f, 90.f}) {
		CAPTURE(textH);
		const ui::SkillInfoLayout l = ui::skillInfoLayout(textH);
		CHECK(l.page.within(above));
		CHECK(l.title.within(l.field));
		CHECK(l.text.within(l.field));
		CHECK(l.title.y >= l.text.y + l.text.h);
		CHECK((textH > 60.f ? l.text.h < textH : l.text.h == doctest::Approx(textH)));
	}
}
