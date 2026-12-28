// Kernavė's seven magic guilds (plan kernave-guilds): a house, a keeper, a shop of stones and books, a membership
// seller elsewhere, a highest rank; the shops.tsv `rank` column; a non-member refused.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/knowledge.h"
#include "../../src/rules/shops.h"
#include "../../src/rules/talk_options.h"
#include "../../src/world/region.h"
#include "../../src/world/item_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/spell_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/shop_row.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct World {
	Tables tables;
	PartyTables party;
	std::map<std::string, Talk> talk;
};

const World& world() {
	static const World w = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
		std::optional<PartyTables> party = loadPartyTables(TABLES_DIR, errors);
		REQUIRE(tables.has_value());
		REQUIRE(party.has_value());
		std::map<std::string, Talk> talk = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
		REQUIRE(errors.empty());
		return World{*tables, *party, talk};
	}();
	return w;
}

struct Guild {
	const char* building;
	const char* award;
	Skill school;
	Rank rank; // the user's, 2026-12-20
};

constexpr Guild GUILDS[] = {
	{"kernave_fire_guild", "guild_fire", Skill::Fire, Rank::Expert},
	{"kernave_air_guild", "guild_air", Skill::Air, Rank::Expert},
	{"water_guild", "guild_water", Skill::Water, Rank::Expert},
	{"earth_guild", "guild_earth", Skill::Earth, Rank::Normal},
	{"body_guild", "guild_body", Skill::Body, Rank::Expert},
	{"spirit_guild", "guild_spirit", Skill::Spirit, Rank::Normal},
	{"mind_guild", "guild_mind", Skill::Mind, Rank::Normal},
};

} // namespace

TEST_CASE("kernave-guilds: seven houses in Kernavė, each a keeper's shop of its school's stones and books") {
	std::vector<std::string> errors;
	const std::optional<Region> kernave = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "kernave"),
		world().tables,
		errors
	);
	REQUIRE(kernave.has_value());
	for (const Guild& g : GUILDS) {
		CAPTURE(g.building);
		CHECK(std::ranges::count(kernave->text.doors, g.building, &RegionDoor::screen) == 1);
		const std::vector<const NpcRow*> inside = world().tables.peopleIn(g.building);
		REQUIRE(inside.size() == 1);
		const ShopRow* shop = shopOf(world().party, inside[0]->id);
		REQUIRE(shop != nullptr);
		CHECK(shop->guild == g.award);
		CHECK(shop->rank == g.rank);
		// Every normal spell of the school, as a stone and as a book; nothing else.
		std::map<std::string, int> forms;
		for (const auto& [id, n] : shop->stock) {
			const SpellRow* spell = world().tables.spell(world().tables.item(id)->teaches);
			REQUIRE(spell != nullptr);
			CHECK(spell->school == g.school);
			forms[spell->id]++;
		}
		for (const SpellRow& s : world().tables.spells)
			if (s.school == g.school && s.rank == Rank::Normal)
				CHECK(forms[s.id] == 2);
	}
}

TEST_CASE("kernave-guilds: a keeper trains its school to the guild's rank and no further, and sells no membership") {
	for (const Guild& g : GUILDS) {
		CAPTURE(g.building);
		const Talk& talk = world().talk.at(world().tables.peopleIn(g.building)[0]->talk);
		CHECK(talk.teaches.empty());
		CHECK(std::ranges::contains(talk.skills, g.school, &SkillTeaching::skill));
		std::vector<RankTeaching> ranks = talk.ranks; // Morta's meditation is no school's (plan skill-trainers)
		std::erase_if(ranks, [](const RankTeaching& r) { return r.skill == Skill::Meditation; });
		CHECK(ranks.size() == (g.rank == Rank::Normal ? 0U : 1U));
		for (const RankTeaching& r : ranks) {
			CHECK(r.skill == g.school);
			CHECK(r.rank == g.rank);
		}
	}
}

TEST_CASE("kernave-guilds: someone else in Kernavė's houses sells each membership, in a tongue every party speaks") {
	std::vector<std::string> errors;
	const std::optional<Region> kernave = loadRegion(
		Paths::findDir(CONTENT_DIR "maps", "kernave"),
		world().tables,
		errors
	);
	REQUIRE(kernave.has_value());
	for (const Guild& g : GUILDS) {
		CAPTURE(g.award);
		int sellers = 0;
		for (const RegionDoor& door : kernave->text.doors)
			for (const NpcRow* who : world().tables.peopleIn(door.screen))
				if (std::ranges::contains(world().talk.at(who->talk).teaches, g.award, &Teaching::id)) {
					sellers++;
					CHECK(std::ranges::contains(who->speaks, "olden"));
				}
		CHECK(sellers == 1);
	}
}

TEST_CASE("kernave-guilds: a stranger gets Leave alone; a member trades") {
	const NpcRow* rusne = world().tables.peopleIn("water_guild")[0];
	const Talker who{rusne, &world().talk.at(rusne->talk), shopOf(world().party, rusne->id)};
	Party p = defaultParty(world().party);
	p.gold = 60;
	CHECK(talkAccess(who, p) == TalkAccess::Barred);
	CHECK(talkOptions(who, p, world().tables, world().party).size() == 1);
	REQUIRE(learn(world().party, p, 0, "guild_water") == LearnCheck::Ok);
	CHECK(p.gold == 0);
	CHECK(talkAccess(who, p) == TalkAccess::Open);
	const std::vector<TalkOption> tiles = talkOptions(who, p, world().tables, world().party);
	CHECK(std::ranges::contains(tiles, TalkOption::Kind::Trade, &TalkOption::kind));
}

TEST_CASE("kernave-guilds: the rank column: normal when empty, only a guild's, no spell above it in the stock") {
	const std::string head = "id\tkeeper\tstock\tguild\trank\n";
	MapErrors errors("s");
	const std::vector<ShopRow> rows = parseShops(
		head + "a\tx\trune_heal 1\tguild_body\t\nb\ty\trune_heal 1\tguild_body\texpert\n",
		errors
	);
	REQUIRE(errors.all().empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].rank == Rank::Normal);
	CHECK(rows[1].rank == Rank::Expert);
	MapErrors bad("s");
	(void)parseShops(head + "a\tx\trune_heal 1\t\texpert\nb\ty\t\tguild_body\tlord\n", bad);
	CHECK(bad.all().size() == 2);

	Tables tables = world().tables;
	std::ranges::find(tables.spells, "heal", &SpellRow::id)->rank = Rank::Expert;
	std::vector<std::string> found;
	PartyTables party = world().party;
	checkShops(party, tables, "t", found);
	CHECK(found.empty()); // the Guild of Body is expert
	for (ShopRow& s : party.shops)
		if (s.guild == "guild_body")
			s.rank = Rank::Normal;
	checkShops(party, tables, "t", found);
	CHECK(found.size() >= 4); // the stones and the books of Heal and of Cure Poison (plan magic-expert)
}
