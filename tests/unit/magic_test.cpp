// Magic's rules without the game (plan magic-normal-spells, src/rules/magic.h, src/world/spell_table.cpp): the spells
// table, learning from a book or a rune stone, whether a cast is allowed, the numbers by skill level and rank, the
// spells on the party (buffs that last and end, heals capped at the maximum, the cures), the first spells of a new
// caster. The spells on monsters: fight_state_test.cpp.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/loot.h"
#include "../../src/rules/afflictions.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_stats.h"
#include "../../src/rules/combat.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/spellbook_page.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/weapon_oils.h"
#include "../../src/world/tables.h"
#include "../../src/world/tsv.h"
#include "../../src/world/spell_row.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include "../../src/core/rng.h"
#include "../../src/rules/shop_row.h"
#include <algorithm>
#include <format>
#include <string>
#include <vector>
#include <array>

namespace {

struct Shipped {
	Tables tables;
	PartyTables party;
};

const Shipped& shipped() {
	static const Shipped s = [] {
		Paths::enterRootDir();
		std::vector<std::string> errors;
		Shipped out{*loadTables(TABLES_DIR, errors), *loadPartyTables(TABLES_DIR, errors)};
		REQUIRE(errors.empty());
		return out;
	}();
	return s;
}

const SpellRow& spell(std::string_view id) {
	const SpellRow* s = shipped().tables.spell(id);
	REQUIRE_MESSAGE(s != nullptr, std::string(id));
	return *s;
}

// The default party; Eglė (3) a sorcerer with fire and air, Bruno (2) spirit and mind, Rūta (1) body.
Party party() {
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		updateMaxima(shipped().tables, shipped().party, c);
	return p;
}

constexpr double NOW = 600.0; // game minutes: day 1, 10:00

} // namespace

TEST_CASE("spells table: the per-rank cells, the school and the target checked") {
	const std::optional<SpellAmount> a = parseSpellAmount("8:1d3+1:20");
	REQUIRE(a);
	CHECK(a->base == Dice{0, 0, 8});
	CHECK(a->perLevel == Dice{1, 3, 1});
	CHECK(a->percent == 20);
	CHECK_FALSE(parseSpellAmount("-")->set);
	CHECK_FALSE(parseSpellAmount("x:1"));
	CHECK_FALSE(parseSpellAmount("1:2:3:4"));
	const std::optional<SpellLength> l = parseSpellLength("60:5");
	REQUIRE(l);
	CHECK(l->minutes == 60);
	CHECK(l->perLevel == 5);
	CHECK_FALSE(parseSpellLength("60"));
	CHECK_FALSE(parseSpellLength("0:0"));

	MapErrors errors("s.tsv");
	const std::vector<SpellRow> rows = parseSpells(
		"id\tname\tschool\tmana\trecovery\ttarget\tparty_from\teffect\tamount\ttext\n"
		"a\tA\tsword\t1\t2\tmonster\t\tbolt\t4:1\tx\n" // not a school
		"b\tB\tfire\t1\t2 2\tmonster\t\tbolt\t4:1\tx\n" // two recoveries
		"c\tC\tfire\t1\t2\tmonster\texpert\tbolt\t4:1\tx\n" // party_from on a monster spell
		"d\tD\tair\t1\t2 2 2 0.5\tcharacter\texpert\tstone_skin\t0:1 0:1 0:2 0:3\tx\n",
		errors
	);
	CHECK(errors.all().size() == 3);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].id == "d");
	CHECK(rows[0].recovery[3] == doctest::Approx(0.5f));
	CHECK(rows[0].partyFrom == Rank::Expert);
	CHECK(rows[0].amount[2].perLevel == Dice{0, 0, 2});
	CHECK(rows[0].icon == "d");
}

TEST_CASE("the cure rows (plan fight-damage-paths): one cure effect, its condition a column; only a cure has one") {
	MapErrors errors("s.tsv");
	const std::vector<SpellRow> rows = parseSpells(
		"id\tname\tschool\tmana\trecovery\ttarget\teffect\tcondition\ttext\n"
		"a\tA\tbody\t1\t2\tcharacter\tcure\tpoisoned\tx\n"
		"b\tB\tbody\t1\t2\tcharacter\tcure\t\tx\n" // a cure of nothing
		"c\tC\tbody\t1\t2\tcharacter\tcure\tgood\tx\n" // good is no condition to cure
		"d\tD\tbody\t1\t2\tcharacter\theal\tweak\tx\n" // a condition on a heal
		"e\tE\tbody\t1\t2\tcharacter\tcure\tbored\tx\n", // not a condition (two errors: and no cure)
		errors
	);
	CHECK(errors.all().size() == 5);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0].effect == SpellEffect::Cure);
	CHECK(rows[0].condition == Condition::Poisoned);
	CHECK(spell("steady_mind").effect == SpellEffect::Cure);
	CHECK(spell("steady_mind").condition == Condition::Afraid);
	CHECK(spell("cure_weakness").effect == SpellEffect::Cure);
	CHECK(spell("cure_weakness").condition == Condition::Weak);
	CHECK(spell("heal").condition == Condition::Good);

	// A new cure is a row: Cure Poison on the same code as Cure Weakness.
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[1].skills[static_cast<size_t>(Skill::Body)] = {2, Rank::Normal};
	const PartyCast nothing = castOnParty(shipped().tables, pt, p, 1, 0, rows[0], NOW, rng);
	CHECK_FALSE(nothing.worked);
	CHECK(nothing.text == "Rūta casts A: Darius is not poisoned");
	setCondition(p.members[0], Condition::Poisoned, NOW);
	const PartyCast cured = castOnParty(shipped().tables, pt, p, 1, 0, rows[0], NOW + 1000, rng); // no age limit
	CHECK(cured.worked);
	CHECK(cured.text == "Rūta casts A: Darius is no longer poisoned");
	CHECK_FALSE(p.members[0].conditions.test(static_cast<size_t>(Condition::Poisoned)));
}

TEST_CASE("the shipped spells: the normal rank of seven schools, each with a book and a rune stone") {
	const Tables& t = shipped().tables;
	CHECK(std::ranges::count(t.spells, Rank::Normal, &SpellRow::rank) == 20);
	// One picture per school and rank, not per spell (the user, 2026-12-16; design.md Magic).
	CHECK(t.item("book_torchlight")->picture == "book_fire_normal");
	CHECK(t.item("book_fire_bolt")->picture == "book_fire_normal");
	CHECK(t.item("rune_fire_bolt")->picture == "rune_fire_normal");
	CHECK(t.item("book_heal")->picture == "book_body_normal");
	// A new caster's first spell: the school's cheapest (plan magic-normal-spells, the user's list).
	const std::vector<std::pair<Skill, const char*>> first = {
		{Skill::Fire, "torchlight"},
		{Skill::Air, "far_sight"},
		{Skill::Water, "water_resistance"},
		{Skill::Earth, "stone_skin"},
		{Skill::Spirit, "see_life"},
		{Skill::Mind, "steady_mind"},
		{Skill::Body, "first_aid"},
	};
	for (const auto& [school, id] : first) {
		const SpellRow* s = firstSpell(t, school);
		REQUIRE(s != nullptr);
		CHECK(s->id == id);
	}
	CHECK(firstSpell(t, Skill::Light) == nullptr);
	// A rune stone for every normal spell, spirit, mind and body too (plan self-runes), looking as its school's others.
	for (const SpellRow& s : t.spells) {
		if (s.rank != Rank::Normal)
			continue;
		const ItemRow* stone = teacherOf(t, s.id);
		REQUIRE_MESSAGE(stone != nullptr, s.id);
		CHECK_MESSAGE(stone->kind == ItemKind::Rune, s.id);
		CHECK(stone->id == "rune_" + s.id);
		const ItemRow* book = t.item("book_" + s.id);
		REQUIRE_MESSAGE(book != nullptr, s.id);
		CHECK_MESSAGE(stone->value < book->value, s.id);
		CHECK(stone->picture.substr(5) == book->picture.substr(5)); // rune_mind_normal, book_mind_normal
	}
	CHECK(t.item("rune_bless")->picture == "rune_spirit_normal");
	CHECK(t.item("rune_strong_mind")->picture == "rune_mind_normal");
}

TEST_CASE("a new caster starts with its schools' first spells to read") {
	Party p = defaultParty(shipped().party);
	std::vector<std::string> errors;
	giveStartingItems(shipped().tables, shipped().party, TABLES_DIR, MEDIA_DIR, p, errors);
	CHECK(errors.empty());
	const auto carries = [&](int member, const char* id) {
		return std::ranges::any_of(p.members[static_cast<size_t>(member)].inventory.items(), [&](const PlacedItem& i) {
			return i.item.id == id;
		});
	};
	CHECK(carries(3, "rune_torchlight")); // Eglė: fire and air
	CHECK(carries(3, "rune_far_sight"));
	CHECK(carries(2, "book_see_life")); // Bruno: spirit and mind; he reads no runes
	CHECK(carries(2, "book_steady_mind"));
	CHECK(carries(1, "rune_first_aid")); // Rūta: body
	CHECK_FALSE(std::ranges::any_of(p.members[0].inventory.items(), [](const PlacedItem& i) {
		return !shipped().tables.item(i.item.id)->teaches.empty();
	})); // Darius casts nothing
}

TEST_CASE("learning: the school at the spell's rank, once; the book used up") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Character& egle = p.members[3];
	const ItemRow& bolt = *t.item("rune_fire_bolt");
	const ItemRow& bless = *t.item("book_bless");
	CHECK(canLearn(t, egle, bless) == SpellLearnCheck::NoSkill);
	const Learn no = learnSpell(t, pt, egle, bless);
	CHECK_FALSE(no.learned);
	CHECK(no.text == "Bless needs the Spirit magic skill");
	const Learn yes = learnSpell(t, pt, egle, bolt);
	CHECK(yes.learned);
	CHECK(yes.text == "Eglė learns Fire Bolt");
	CHECK(knowsSpell(egle, "fire_bolt"));
	CHECK(canLearn(t, egle, bolt) == SpellLearnCheck::Known);
	SpellRow expertBolt = spell("fire_bolt");
	expertBolt.rank = Rank::Expert;
	Tables t2 = t;
	*std::ranges::find(t2.spells, "fire_bolt", &SpellRow::id) = expertBolt;
	Character fresh = p.members[3];
	fresh.spells.clear();
	CHECK(canLearn(t2, fresh, bolt) == SpellLearnCheck::RankTooLow);
	CHECK(canLearn(t, p.members[3], *t.item("sword")) == SpellLearnCheck::NotASpell);
}

TEST_CASE("casting: known, able, ready, the mana") {
	const PartyTables& pt = shipped().party;
	Party p = party();
	Character& egle = p.members[3];
	const SpellRow& bolt = spell("fire_bolt");
	CHECK(canCast(pt, egle, bolt, false) == CastCheck::NotKnown);
	egle.spells.push_back("fire_bolt");
	CHECK(canCast(pt, egle, bolt, false) == CastCheck::Ok);
	CHECK(canCast(pt, egle, bolt, true) == CastCheck::Recovering);
	egle.mana = 3;
	CHECK(canCast(pt, egle, bolt, false) == CastCheck::Mana);
	CHECK(castRefusal(egle, bolt, CastCheck::Mana) == "Eglė has too little mana for Fire Bolt (3 of 4)");
	egle.mana = 20;
	loseHealth(egle, 100);
	CHECK(canCast(pt, egle, bolt, false) == CastCheck::CannotAct);
}

TEST_CASE("the numbers: rolled once per level, by the caster's rank") {
	Rng rng(3);
	const SpellRow& bolt = spell("fire_bolt");
	CHECK(rollAmount(bolt, {3, Rank::Normal}, 0, rng) == 7); // 4 + 1 a level
	for (int i = 0; i < 50; i++) {
		const int expert = rollAmount(bolt, {5, Rank::Expert}, 0, rng); // 6 + 1d3 a level
		CHECK(expert >= 11);
		CHECK(expert <= 21);
		const int master = rollAmount(bolt, {7, Rank::Master}, 0, rng); // 8 + 1d3+1 a level
		CHECK(master >= 8 + 14);
		CHECK(master <= 8 + 28);
	}
	CHECK(amountRange(bolt.amount[1], 5) == std::pair{11, 21});
	const SpellRow& heal = spell("heal");
	CHECK(rollAmount(heal, {10, Rank::Grandmaster}, 100, rng) == 20 + 15 + 40); // 20 % of 100 + 15 + 4 a level
	CHECK(lengthMinutes(spell("bless"), {4, Rank::Expert}) == doctest::Approx(60.0 + 4 * 15));
	CHECK(lengthMinutes(spell("see_life"), {2, Rank::Grandmaster}) == doctest::Approx(1440.0 + 120));
	CHECK(lengthMinutes(spell("fire_bolt"), {4, Rank::Expert}) == 0.0);
	CHECK(bolt.recovery[3] == doctest::Approx(bolt.recovery[0] / 4.f)); // grandmaster: 4 times faster
	CHECK_FALSE(wholeParty(spell("stone_skin"), Rank::Normal));
	CHECK(wholeParty(spell("stone_skin"), Rank::Expert));
	CHECK(wholeParty(spell("fire_resistance"), Rank::Normal));
}

TEST_CASE("buffs on the party: they add, last their length and end; a cast again renews") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	Character& egle = p.members[3];
	egle.skills[static_cast<size_t>(Skill::Earth)] = {3, Rank::Normal};
	const int fire = currentResistance(t, p.members[0], Resistance::Fire);
	// Stone Skin at normal: one character, +1 a level, an hour a level.
	const PartyCast skin = castOnParty(t, pt, p, 3, 0, spell("stone_skin"), NOW, rng);
	CHECK(skin.worked);
	CHECK(skin.text == "Eglė casts Stone Skin on Darius: +3 for 3 hours");
	CHECK(armourClass(t, pt, p.members[0]).spells == 3);
	CHECK(armourClass(t, pt, p.members[1]).spells == 0);
	CHECK(p.members[1].buffs.empty());
	// Fire Resistance: every character, +1 a level at normal.
	egle.skills[static_cast<size_t>(Skill::Fire)] = {2, Rank::Normal};
	CHECK(castOnParty(t, pt, p, 3, -1, spell("fire_resistance"), NOW, rng).worked);
	for (const Character& c : p.members)
		CHECK(buffAmount(c, SpellEffect::Resist, Skill::Fire) == 2);
	CHECK(currentResistance(t, p.members[0], Resistance::Fire) == fire + 2);
	CHECK(buffAmount(p.members[0], SpellEffect::Resist, Skill::Water) == 0);
	// Renewed, not stacked.
	CHECK(castOnParty(t, pt, p, 3, 0, spell("stone_skin"), NOW + 60, rng).worked);
	CHECK(armourClass(t, pt, p.members[0]).spells == 3);
	CHECK(p.members[0].buffs.size() == 2);
	// Torchlight, Far Sight: the party's.
	CHECK(castOnParty(t, pt, p, 3, -1, spell("torchlight"), NOW, rng).worked);
	REQUIRE(partyBuff(p, SpellEffect::Light) != nullptr);
	CHECK(partyBuff(p, SpellEffect::Light)->amount == 15); // the radius at normal
	// They end at their time: the fire resistance and the light after 2 hours, the renewed skin after 4.
	CHECK(expireBuffs(p, NOW + 119).empty());
	const std::vector<std::string> ended = expireBuffs(p, NOW + 120);
	CHECK(ended == std::vector<std::string>{"torchlight", "fire_resistance"});
	CHECK(partyBuff(p, SpellEffect::Light) == nullptr);
	CHECK(armourClass(t, pt, p.members[0]).spells == 3);
	CHECK(expireBuffs(p, NOW + 240) == std::vector<std::string>{"stone_skin"});
	CHECK(armourClass(t, pt, p.members[0]).spells == 0);
}

TEST_CASE("Life Water: maximum health up, health itself not; at its end health above the maximum drops") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	Character& ruta = p.members[1];
	ruta.skills[static_cast<size_t>(Skill::Water)] = {5, Rank::Expert};
	const int max = p.members[0].healthMax, health = p.members[0].health;
	CHECK(castOnParty(t, pt, p, 1, 2, spell("life_water"), NOW, rng).worked); // expert: the whole party
	for (Character& c : p.members)
		updateMaxima(t, pt, c);
	CHECK(p.members[0].healthMax == max + 5);
	CHECK(p.members[0].health == health);
	p.members[0].health = max + 5;
	expireBuffs(p, NOW + 300);
	updateMaxima(t, pt, p.members[0]);
	CHECK(p.members[0].healthMax == max);
	CHECK(p.members[0].health == max);
}

TEST_CASE("Bless adds to the attack; Strong Mind to the maximum mana") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[2].skills[static_cast<size_t>(Skill::Spirit)] = {2, Rank::Normal};
	const int attack = meleeAttack(t, pt, p.members[0]).bonus();
	CHECK(castOnParty(t, pt, p, 2, 0, spell("bless"), NOW, rng).worked);
	CHECK(meleeAttack(t, pt, p.members[0]).bonus() == attack + 3); // 1 + 1 a level
	const int mana = p.members[3].manaMax;
	p.members[2].skills[static_cast<size_t>(Skill::Mind)] = {2, Rank::Normal};
	CHECK(castOnParty(t, pt, p, 2, 3, spell("strong_mind"), NOW, rng).worked);
	updateMaxima(t, pt, p.members[3]);
	CHECK(p.members[3].manaMax == mana + 2);
}

TEST_CASE("heals: never past the maximum, not on the dead; the unconscious wake") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	Character& darius = p.members[0];
	darius.health = darius.healthMax - 2;
	const PartyCast healed = castOnParty(t, pt, p, 1, 0, spell("heal"), NOW, rng);
	CHECK(healed.worked);
	CHECK(healed.text == "Rūta heals Darius for 2");
	CHECK(darius.health == darius.healthMax);
	loseHealth(darius, darius.healthMax); // unconscious at 0
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	for (int i = 0; i < 20; i++) {
		darius.health = 0;
		CHECK(castOnParty(t, pt, p, 1, 0, spell("first_aid"), NOW, rng).worked);
		CHECK(darius.health >= 4); // 4 to 12 at normal, whatever the level
		CHECK(darius.health <= 12);
	}
	updateHealthConditions(darius);
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	loseHealth(darius, 200);
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Dead)));
	const PartyCast dead = castOnParty(t, pt, p, 1, 0, spell("heal"), NOW, rng);
	CHECK_FALSE(dead.worked);
	CHECK(darius.health < 0);
}

TEST_CASE("Cure Weakness: only a weakness younger than its limit; Steady Mind cures and from master guards") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	Character& darius = p.members[0];
	p.members[1].skills[static_cast<size_t>(Skill::Body)] = {2, Rank::Normal}; // 15 minutes a level: 30
	CHECK_FALSE(castOnParty(t, pt, p, 1, 0, spell("cure_weakness"), NOW, rng).worked); // not weak
	setCondition(darius, Condition::Weak, NOW);
	const PartyCast old = castOnParty(t, pt, p, 1, 0, spell("cure_weakness"), NOW + 31, rng);
	CHECK_FALSE(old.worked);
	CHECK(old.text == "Cure Weakness: Darius was weak too long ago (at most 30 minutes)");
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Weak)));
	CHECK(castOnParty(t, pt, p, 1, 0, spell("cure_weakness"), NOW + 30, rng).worked);
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Weak)));
	setCondition(darius, Condition::Weak, 0.0);
	p.members[1].skills[static_cast<size_t>(Skill::Body)] = {10, Rank::Grandmaster}; // no limit
	CHECK(castOnParty(t, pt, p, 1, 0, spell("cure_weakness"), NOW * 100, rng).worked);

	Character& bruno = p.members[2];
	setCondition(darius, Condition::Afraid, NOW);
	setCondition(p.members[3], Condition::Afraid, NOW);
	CHECK(castOnParty(t, pt, p, 2, 0, spell("steady_mind"), NOW, rng).worked); // normal: one character
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Afraid)));
	CHECK(p.members[3].conditions.test(static_cast<size_t>(Condition::Afraid)));
	CHECK(setCondition(darius, Condition::Afraid, NOW)); // no guard at normal
	bruno.skills[static_cast<size_t>(Skill::Mind)] = {7, Rank::Master};
	CHECK(castOnParty(t, pt, p, 2, -1, spell("steady_mind"), NOW, rng).worked); // the whole party, a guard
	CHECK_FALSE(p.members[3].conditions.test(static_cast<size_t>(Condition::Afraid)));
	CHECK_FALSE(setCondition(darius, Condition::Afraid, NOW + 1));
	expireBuffs(p, NOW + 60 + 7 * 30);
	CHECK(setCondition(darius, Condition::Afraid, NOW + 300));
}

// --- The expert rank (plan magic-expert) ---

TEST_CASE(
	"magic-expert: each spell has a book, a scroll and, elemental or Cure Poison, a stone and a stick, all sold"
) {
	const Tables& t = shipped().tables;
	const auto sold = [](const std::string& item) {
		return std::ranges::any_of(shipped().party.shops, [&](const ShopRow& s) {
			return std::ranges::any_of(s.stock, [&](const auto& ware) { return ware.first == item; });
		});
	};
	int expert = 0;
	for (const SpellRow& s : t.spells) {
		if (s.rank != Rank::Expert)
			continue;
		CAPTURE(s.id);
		expert++;
		const std::string school = SKILL_NAMES[static_cast<size_t>(s.school)];
		const ItemRow* book = t.item("book_" + s.id);
		REQUIRE(book != nullptr);
		CHECK(book->teaches == s.id);
		CHECK(book->picture == "book_" + school + "_expert"); // another look than the normal rank's
		CHECK(book->value == std::max(160, 40 * s.mana));
		const ItemRow* scroll = t.item("scroll_" + s.id);
		REQUIRE(scroll != nullptr);
		CHECK(scroll->castRank == Rank::Expert);
		CHECK(scroll->picture == "scroll_" + school + "_expert"); // plan spell-scroll-looks
		const bool elemental = s.school == Skill::Fire || s.school == Skill::Air || s.school == Skill::Water ||
							   s.school == Skill::Earth;
		const ItemRow* stone = t.item("rune_" + s.id);
		const ItemRow* stick = t.item("rune_stick_" + s.id);
		REQUIRE((stone != nullptr) == (elemental || s.id == "cure_poison")); // the user, 2026-12-15
		REQUIRE((stick != nullptr) == (stone != nullptr));
		if (stone != nullptr) {
			CHECK(stone->picture == "rune_" + school + "_expert");
			CHECK(stick->picture == "rune_stick_" + school + "_expert"); // plan rune-stick-looks
			CHECK(stone->value < book->value);
			CHECK(stone->signs == stick->signs);
			CHECK(sold(stone->id));
			CHECK(sold(stick->id));
		}
		CHECK(sold(book->id));
	}
	CHECK(sold("scroll_free_limbs")); // since the bog ghost paralyses (plan monster-spells)
	CHECK(expert >= 19);
}

TEST_CASE("magic-expert: a normal caster cannot learn one, an expert can; the info box begins at expert") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Character& egle = p.members[3];
	const ItemRow& stone = *t.item("rune_thunderbolt");
	const Learn no = learnSpell(t, pt, egle, stone);
	CHECK_FALSE(no.learned);
	CHECK(no.text == "Thunderbolt needs Air magic at Expert: Eglė is at Normal");
	egle.skills[static_cast<size_t>(Skill::Air)] = {4, Rank::Expert};
	CHECK(learnSpell(t, pt, egle, stone).learned);
	const SpellInfoBox box = spellInfoBox(pt, spell("thunderbolt"));
	CHECK(box.ranks[0] == "Normal: -");
	CHECK(box.ranks[1] == "Expert: 1d8 a level damage");
	CHECK(box.ranks[2] == "Master: 1d8+1 a level damage, ready again after 2 seconds");
	CHECK(box.ranks[3] == "Grandmaster: 1d8+1 a level damage, 4 times faster");
}

TEST_CASE("magic-expert: the bolts beat their school's normal one a second, and cost more mana a point") {
	const std::vector<std::pair<const char*, const char*>> bolts = {
		{"ice_spear", "water_jet"},
		{"thunderbolt", "fire_bolt"},
		{"flying_stone", "fire_bolt"},
		{"blight", "fire_bolt"}
	};
	const auto average = [](const SpellRow& s, size_t rank, int level) {
		const auto [low, high] = amountRange(s.amount[rank], level);
		return static_cast<float>(low + high) / 2.f;
	};
	for (const auto& [expert, normal] : bolts) {
		CAPTURE(expert);
		const SpellRow& e = spell(expert);
		const SpellRow& n = spell(normal);
		CHECK(e.rank == Rank::Expert);
		CHECK_FALSE(e.amount[0].set);
		for (const auto& [rank, level] :
			 std::vector<std::pair<size_t, int>>{{1, 4}, {1, 5}, {1, 10}, {2, 7}, {2, 10}}) {
			CAPTURE(rank);
			CAPTURE(level);
			CHECK(average(e, rank, level) / e.recovery[rank] > average(n, rank, level) / n.recovery[rank]);
			CHECK(
				average(e, rank, level) / static_cast<float>(e.mana) <
				average(n, rank, level) / static_cast<float>(n.mana)
			);
		}
	}
}

TEST_CASE("magic-expert: the resistances add to their own, 2, 3 and 5 a level; a stronger potion counts instead") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Rng rng(1);
	const std::vector<std::tuple<const char*, Skill, Resistance>> all = {
		{"air_resistance", Skill::Air, Resistance::Air},
		{"earth_resistance", Skill::Earth, Resistance::Earth},
		{"body_resistance", Skill::Body, Resistance::Body},
	};
	for (const auto& [id, school, resistance] : all) {
		CAPTURE(id);
		for (const auto& [rank, a] :
			 std::vector<std::pair<Rank, int>>{{Rank::Expert, 2}, {Rank::Master, 3}, {Rank::Grandmaster, 5}}) {
			Party p = party();
			p.members[3].skills[static_cast<size_t>(school)] = {4, rank};
			const int before = currentResistance(t, p.members[0], resistance);
			CHECK(castOnParty(t, pt, p, 3, -1, spell(id), NOW, rng).worked);
			CHECK(currentResistance(t, p.members[0], resistance) == before + 4 * a);
			CHECK(buffAmount(p.members[0], SpellEffect::Resist, Skill::Fire) == 0);
			Buff potion{"potion_x", SpellEffect::Resist, school, Rank::Normal, 4 * a + 1, NOW + 60};
			addBuff(p.members[0].buffs, potion);
			CHECK(currentResistance(t, p.members[0], resistance) == before + 4 * a + 1); // the stronger, not the sum
		}
	}
}

TEST_CASE("magic-expert: Battle Song: blows and shots do 2 + 1 a level more; not beside a stronger potion") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[2].skills[static_cast<size_t>(Skill::Spirit)] = {4, Rank::Expert};
	p.members[0].doll[static_cast<size_t>(Slot::Ranged)] = Item{"bow"};
	const PartyCast song = castOnParty(t, pt, p, 2, -1, spell("battle_song"), NOW, rng);
	CHECK(song.worked);
	CHECK(song.text == "Bruno casts Battle Song on the party: +6 for 1 hour 20 minutes");
	for (const Character& c : p.members)
		CHECK(meleeAttack(t, pt, c).spellDamage == 6);
	CHECK(rangedAttack(t, pt, p.members[0]).spellDamage == 6);
	addBuff(p.members[0].buffs, Buff{"potion_x", SpellEffect::Damage, Skill::None, Rank::Normal, 5, NOW + 30});
	CHECK(meleeAttack(t, pt, p.members[0]).spellDamage == 6);
	expireBuffs(p, NOW + 81);
	CHECK(meleeAttack(t, pt, p.members[1]).spellDamage == 0);
}

TEST_CASE("magic-expert: the cures: an hour a level at expert, a day at master, any age at grandmaster") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Rng rng(1);
	const std::vector<std::tuple<const char*, Skill, Condition>> all = {
		{"cure_poison", Skill::Body, Condition::Poisoned},
		{"lift_curse", Skill::Spirit, Condition::Cursed},
		{"free_limbs", Skill::Mind, Condition::Paralysed},
	};
	for (const auto& [id, school, condition] : all) {
		CAPTURE(id);
		Party p = party();
		Character& darius = p.members[0];
		SkillLevel& skill = p.members[1].skills[static_cast<size_t>(school)];
		const auto cures = [&, &spellId = id, &ill = condition](Rank rank, double minutes) {
			skill = {4, rank};
			darius.conditions.reset();
			setCondition(darius, ill, NOW);
			const bool worked = castOnParty(t, pt, p, 1, 0, spell(spellId), NOW + minutes, rng).worked;
			CHECK(worked != darius.conditions.test(static_cast<size_t>(ill)));
			return worked;
		};
		CHECK(cures(Rank::Expert, 240));
		CHECK_FALSE(cures(Rank::Expert, 241)); // too old: it stays
		CHECK(cures(Rank::Master, 4 * 1440));
		CHECK_FALSE(cures(Rank::Master, 4 * 1440 + 1));
		CHECK(cures(Rank::Grandmaster, 100000));
	}
}

// --- Its new effects (plan magic-expert-effects) ---

TEST_CASE("magic-expert-effects: Burning Blade coats every weapon worn, takes an oil's place, ends by the clock") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[3].skills[static_cast<size_t>(Skill::Fire)] = {4, Rank::Expert};
	Character& darius = p.members[0];
	darius.doll = {};
	Item& sword = darius.doll[static_cast<size_t>(Slot::MainHand)] = Item{"sword"};
	Item& bow = darius.doll[static_cast<size_t>(Slot::Ranged)] = Item{"bow"};
	sword.coat = {DamageType::Poison, 9, NOW + 1000};
	const PartyCast cast = castOnParty(t, pt, p, 3, 0, spell("burning_blade"), NOW, rng);
	CHECK(cast.worked);
	CHECK(cast.text == "Eglė casts Burning Blade: Darius's weapons do fire damage +3 for 4 hours");
	for (const Item* weapon : {&sword, &bow}) {
		CHECK(weapon->coat.type == DamageType::Fire);
		CHECK(weapon->coat.damage == 3);
	}
	const std::vector<DamagePart> parts = rollEnchantmentDamage(t, darius, Blow::Melee, rng);
	REQUIRE(parts.size() == 1);
	CHECK(parts[0].type == DamageType::Fire);
	CHECK(parts[0].amount == 3);
	CHECK(expireCoats(t, p, NOW + 239).empty());
	CHECK(expireCoats(t, p, NOW + 240).size() == 2);
	CHECK_FALSE(sword.coat.on());
	darius.doll = {};
	CHECK_FALSE(castOnParty(t, pt, p, 3, 0, spell("burning_blade"), NOW, rng).worked);
	CHECK(
		targetRefusal(t, p, spell("burning_blade"), 0, {4, Rank::Expert}, 1000.0) ==
		"Burning Blade: Darius holds no weapon"
	);
}

TEST_CASE("magic-expert-effects: Quickening: blows, shots and spells sooner; at its end weak, but not after a night") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	Character& egle = p.members[3];
	egle.skills[static_cast<size_t>(Skill::Fire)] = {4, Rank::Expert};
	const float blow = recoverySeconds(t, pt, egle, Blow::Melee);
	const float bolt = spellRecovery(t, pt, egle, spell("fire_bolt"), Rank::Expert);
	CHECK(castOnParty(t, pt, p, 3, -1, spell("quickening"), NOW, rng).worked);
	CHECK(recoverySeconds(t, pt, egle, Blow::Melee) < blow);
	CHECK(spellRecovery(t, pt, egle, spell("fire_bolt"), Rank::Expert) == doctest::Approx(bolt - 2.5f * 0.2f));
	egle.buffs[0].amount = 1000;
	CHECK(spellRecovery(t, pt, egle, spell("fire_bolt"), Rank::Expert) == doctest::Approx(2.5f * 0.3f)); // the floor
	const double end = NOW + 64;
	CHECK(tireHasted(p, end - 1).empty());
	setCondition(p.members[1], Condition::Dead, NOW);
	Party slept = p;
	CHECK(tireHasted(p, end) == "The haste leaves them weak");
	CHECK(egle.conditions.test(static_cast<size_t>(Condition::Weak)));
	CHECK(egle.conditionSince[static_cast<size_t>(Condition::Weak)] == end);
	CHECK_FALSE(p.members[1].conditions.test(static_cast<size_t>(Condition::Weak))); // the dead are not
	CHECK(tireHasted(slept, end + 8 * 60).empty()); // it ended on the road, a night ago
}

TEST_CASE("magic-expert-effects: Held Soul: a blow that kills leaves the character unconscious while it lasts") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[2].skills[static_cast<size_t>(Skill::Spirit)] = {4, Rank::Expert};
	Character& darius = p.members[0];
	Character& egle = p.members[3];
	CHECK(castOnParty(t, pt, p, 2, 0, spell("held_soul"), NOW, rng).worked);
	CHECK(egle.buffs.empty()); // one character until master
	loseHealth(darius, 10000);
	CHECK(darius.health == 1 - darius.attribute(Attribute::Endurance));
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Dead)));
	expireBuffs(p, NOW + 1000);
	updateHealthConditions(darius);
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Dead))); // its end kills no one
	loseHealth(darius, 1);
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Dead)));
	CHECK(targetRefusal(t, p, spell("held_soul"), 0, {4, Rank::Expert}, 1000.0) == "Held Soul: Darius is dead already");
}

TEST_CASE("magic-expert-effects: Slow Mending: 2 health every 10 minutes, no more than the maximum, wakes one") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	p.members[1].skills[static_cast<size_t>(Skill::Body)] = {4, Rank::Expert};
	Character& darius = p.members[0];
	darius.healthMax = 1000;
	darius.health = -1;
	updateHealthConditions(darius);
	CHECK(castOnParty(t, pt, p, 1, 0, spell("slow_mending"), NOW, rng).worked);
	regenerate(p, NOW, NOW + 9.9);
	CHECK(darius.health == -1);
	regenerate(p, NOW + 9.9, NOW + 10);
	CHECK(darius.health == 1);
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	// Minute by minute or in one step over a rest, the same; it ends with the buff, after 4 hours of the 8.
	Party leap = p;
	for (int m = 10; m < 480; m++)
		regenerate(p, NOW + m, NOW + m + 1);
	regenerate(leap, NOW + 10, NOW + 480);
	CHECK(darius.health == 1 + 23 * 2);
	CHECK(leap.members[0].health == darius.health);
	darius.healthMax = 48;
	regenerate(p, NOW + 60, NOW + 120);
	CHECK(darius.health == 48);
	setCondition(darius, Condition::Dead, NOW);
	darius.health = 1;
	regenerate(p, NOW + 60, NOW + 120);
	CHECK(darius.health == 1);
}

TEST_CASE("magic-expert-effects: the info box's words for the new effects") {
	const PartyTables& pt = shipped().party;
	const auto expert = [&](const char* id) { return spellInfoBox(pt, spell(id)).ranks[1]; };
	CHECK(expert("circle_of_flames") == "Expert: 4 + 1d4 a level damage, radius 6 m");
	CHECK(expert("bursting_flame") == "Expert: 1d6 a level damage, radius 3 m");
	CHECK(
		expert("icy_breath") == "Expert: 2 + 1d3 a level damage, reach 8 m, slowed to 1/2 of its speed for 5 minutes"
	);
	CHECK(expert("burning_blade") == "Expert: fire damage +3, lasts 1 hour a level, one character");
	CHECK(expert("quickening") == "Expert: 10 speed points off every recovery, lasts 1 hour + 1 minute a level");
	CHECK(expert("wind_wall") == "Expert: 50 % off a missile's damage, lasts 1 hour + 5 minutes a level");
	CHECK(expert("held_soul") == "Expert: lasts 1 hour + 5 minutes a level, one character");
	CHECK(expert("slow_mending") == "Expert: 2 health every 10 minutes, lasts 1 hour a level, one character");
}

TEST_CASE("monster-conditions: the info box's words; which spells may bring a condition") {
	const PartyTables& pt = shipped().party;
	const auto line = [&](const char* id, size_t rank) { return spellInfoBox(pt, spell(id)).ranks[rank]; };
	CHECK(line("heavy_feet", 1) == "Expert: slowed to 1/2 of its speed for 10 minutes a level");
	CHECK(line("heavy_feet", 3) == "Grandmaster: slowed to 1/8 of its speed for 20 minutes a level");
	CHECK(line("knock_down", 2) == "Master: stunned for 4 minutes");
	CHECK(line("dread", 1) == "Expert: frightened for 5 minutes + 1 minute a level");
	CHECK(line("calm", 1) == "Expert: calmed for 30 minutes + 5 minutes a level");
	CHECK(line("calm", 0) == "Normal: -");
	const auto errors = [](const std::string& cells) {
		MapErrors out("s.tsv");
		parseSpells(
			"id\tname\tschool\tmana\trecovery\ttarget\teffect\tcondition\tlength\ttext\nx\tX\tmind\t1\t1\tmonster\t" +
				cells + "\tWhat it does.\n",
			out
		);
		return out.all().size();
	};
	CHECK(errors("afflict\tfrightened\t5:1") == 0);
	CHECK(errors("bolt\tslowed\t5:0") == 0);
	CHECK(errors("bolt\t\t-") == 0);
	CHECK(errors("afflict\t\t5:1") > 0); // which?
	CHECK(errors("afflict\tturned\t5:1") > 0); // Turn Undead's own
	CHECK(errors("afflict\tstunned\t-") > 0); // how long?
	CHECK(errors("light\tslowed\t5:0") > 0);
}

TEST_CASE(
	"magic-master: each spell has a scroll at level 7, the four elements a stick too, a book, no stone; the two "
	"without use "
	"sold "
	"and found nowhere"
) {
	const Tables& t = shipped().tables;
	int master = 0;
	for (const SpellRow& s : t.spells) {
		if (s.rank != Rank::Master)
			continue;
		CAPTURE(s.id);
		master++;
		const std::string school = SKILL_NAMES[static_cast<size_t>(s.school)];
		// Plan magic-master-teachers: from books alone (the user, 2026-12-27).
		const ItemRow* book = t.item("book_" + s.id);
		REQUIRE(book != nullptr);
		CHECK(teacherOf(t, s.id) == book);
		CHECK(t.item("rune_" + s.id) == nullptr);
		CHECK(book->picture == "book_" + school + "_master");
		CHECK(book->value == std::max(160, 40 * s.mana));
		const ItemRow* scroll = t.item("scroll_" + s.id);
		const ItemRow* stick = t.item("rune_stick_" + s.id);
		REQUIRE(scroll != nullptr);
		// Plan magic-master-self: from expert on spirit, mind and body are the books'.
		CHECK((stick == nullptr) == (s.school == Skill::Spirit || s.school == Skill::Mind || s.school == Skill::Body));
		const bool useless = s.id == "soften_stone" || s.id == "clear_mind";
		for (const ItemRow* item : {scroll, stick}) {
			if (item == nullptr)
				continue;
			CHECK(item->castLevel == 7);
			CHECK(item->castRank == Rank::Master);
			CHECK(item->picture.ends_with(school + "_master"));
			CHECK((treasureLevel(*item) == 0) == useless);
		}
		CHECK(scroll->value >= 13 * s.mana - 5);
		CHECK((stick == nullptr || stick->value < scroll->value));
		for (const ShopRow& shop : shipped().party.shops)
			for (const auto& [ware, count] : shop.stock)
				if (ware == scroll->id || (stick != nullptr && ware == stick->id)) {
					CHECK(count == 1);
					CHECK_FALSE(useless);
				}
	}
	CHECK(master == 18);
}

TEST_CASE("magic-master: the info box's words; Soften Stone: a day a level at master, any age at grandmaster") {
	const PartyTables& pt = shipped().party;
	const auto line = [&](const char* id, size_t rank) { return spellInfoBox(pt, spell(id)).ranks[rank]; };
	CHECK(line("falling_fire", 1) == "Expert: -");
	CHECK(line("falling_fire", 2) == "Master: 8 + 1 a level damage each, 12 balls");
	CHECK(line("sea_of_flames", 2) == "Master: 12 + 1 a level damage, reach 30 m");
	CHECK(
		line("burning_cloak", 2) == "Master: 4 + 1 a level damage every 3 seconds, radius 3 m, lasts 3 minutes a level"
	);
	CHECK(line("crushing_air", 3) == "Grandmaster: 12 + 1d10 a level damage, 2 times faster");
	CHECK(line("unseen", 2) == "Master: lasts 10 minutes a level");
	CHECK(line("way_home", 2) == "Master: -");
	Party p = party();
	Rng rng(1);
	const auto stoned = static_cast<size_t>(Condition::Stoned);
	const auto soften = [&](double since, SkillLevel known) {
		p.members[0].conditions.set(stoned);
		p.members[0].conditionSince[stoned] = since;
		return castOnParty(shipped().tables, pt, p, 3, 0, spell("soften_stone"), 20000.0, rng, known);
	};
	CHECK_FALSE(soften(20000.0 - 7 * 1440 - 1, {7, Rank::Master}).worked);
	CHECK(p.members[0].conditions.test(stoned));
	CHECK(soften(20000.0 - 7 * 1440 + 1, {7, Rank::Master}).worked);
	CHECK_FALSE(p.members[0].conditions.test(stoned));
	CHECK(soften(0.0, {10, Rank::Grandmaster}).worked);
}

TEST_CASE("magic-master-self: Call Back: one dead at most a day a level; 1 health, weak; not a stone one") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	const SpellRow& s = spell("call_back");
	constexpr auto DEAD = static_cast<size_t>(Condition::Dead);
	constexpr SkillLevel SCROLL = {7, Rank::Master};
	Party p = party();
	Character& darius = p.members[0];
	Rng rng(1);
	CHECK(targetRefusal(t, p, s, 0, SCROLL, 5000.0) == "Call Back: Darius is not dead");
	loseHealth(darius, 500);
	REQUIRE(darius.conditions.test(DEAD));
	stampDeaths(p, 5000.0);
	CHECK(darius.conditionSince[DEAD] == 5000.0);
	stampDeaths(p, 9000.0); // the first counts
	CHECK(darius.conditionSince[DEAD] == 5000.0);
	CHECK(targetRefusal(t, p, s, 0, SCROLL, 5000.0 + 7 * 1440).empty());
	CHECK(targetRefusal(t, p, s, 0, SCROLL, 5001.0 + 7 * 1440).contains("too long ago"));
	CHECK(targetRefusal(t, p, s, 0, {10, Rank::Grandmaster}, 1e6).empty());
	darius.conditions.set(static_cast<size_t>(Condition::Stoned));
	CHECK(targetRefusal(t, p, s, 0, SCROLL, 5000.0) == "Call Back: Darius is stone");
	darius.conditions.reset(static_cast<size_t>(Condition::Stoned));

	CHECK(castOnParty(t, pt, p, 3, 0, s, 6000.0, rng, SCROLL).worked);
	CHECK_FALSE(darius.conditions.test(DEAD));
	CHECK_FALSE(darius.conditions.test(static_cast<size_t>(Condition::Unconscious)));
	CHECK(darius.conditions.test(static_cast<size_t>(Condition::Weak)));
	CHECK(darius.health == 1);
	loseHealth(darius, 500); // dies again: its own time
	stampDeaths(p, 7000.0);
	CHECK(darius.conditionSince[DEAD] == 7000.0);
}

TEST_CASE("magic-master-self: Shared Bread: the pot dealt out evenly, none past the maximum, not to the dead") {
	CHECK(evenShares(10, {100, 100, 100}) == std::vector<int>{4, 3, 3});
	CHECK(evenShares(100, {10, 100, 20}) == std::vector<int>{10, 70, 20});
	CHECK(evenShares(500, {10, 20}) == std::vector<int>{10, 20});
	CHECK(evenShares(2, {}).empty());

	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	const SpellRow& s = spell("shared_bread");
	constexpr SkillLevel SCROLL = {7, Rank::Master};
	Party p = party();
	Rng rng(1);
	for (Character& c : p.members)
		c.healthMax = c.health = 60;
	p.members[0].health = 3;
	loseHealth(p.members[1], 65); // unconscious
	loseHealth(p.members[2], 500);
	REQUIRE(p.members[1].health == -5);
	CHECK(castOnParty(t, pt, p, 3, -1, s, 6000.0, rng, SCROLL).worked); // 3 - 5 + 60 + 21 = 79
	CHECK(p.members[0].health == 27);
	CHECK(p.members[1].health == 26);
	CHECK(p.members[3].health == 26);
	CHECK_FALSE(p.members[1].conditions.test(static_cast<size_t>(Condition::Unconscious)));
	CHECK(p.members[2].conditions.test(static_cast<size_t>(Condition::Dead)));

	p.members[0].health = -20; // too little: nobody is killed by the sharing
	p.members[1].health = -20;
	p.members[3].health = 5;
	CHECK(targetRefusal(t, p, s, -1, SCROLL, 6000.0).contains("too little health"));
}

TEST_CASE("magic-master-self: Cure Disease and Clear Mind: an hour a level; the info box's words") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Rng rng(1);
	const auto cure = [&](const char* id, Condition k, double ago) {
		p.members[0].conditions.set(static_cast<size_t>(k));
		p.members[0].conditionSince[static_cast<size_t>(k)] = 5000.0 - ago;
		const bool worked = castOnParty(t, pt, p, 3, 0, spell(id), 5000.0, rng, SkillLevel{7, Rank::Master}).worked;
		return worked && !p.members[0].conditions.test(static_cast<size_t>(k));
	};
	CHECK(cure("cure_disease", Condition::Diseased, 419));
	CHECK_FALSE(cure("cure_disease", Condition::Diseased, 421));
	CHECK(cure("clear_mind", Condition::Insane, 419));
	CHECK_FALSE(cure("clear_mind", Condition::Insane, 421));
	const auto line = [&](const char* id, size_t rank) { return spellInfoBox(pt, spell(id)).ranks[rank]; };
	CHECK(line("call_back", 1) == "Expert: -");
	CHECK(line("call_back", 2) == "Master: dead for at most 1 day a level, one character");
	CHECK(line("call_back", 3) == "Grandmaster: dead for any time, one character");
	CHECK(line("shared_bread", 2) == "Master: 3 a level health more to share");
	CHECK(line("soul_lash", 2) == "Master: 10 + 2d4 a level damage, reach 4 m");
	CHECK(line("great_dread", 2).contains("reach 30 m"));
	CHECK(line("ward_of_flesh", 2) == "Master: 1 a level ills kept off each one, lasts 1 hour a level");
}

TEST_CASE("the spellbook's schools and slots; the quick spell on the Stats page") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Character& bruno = p.members[2];
	CHECK(knownSchools(pt, bruno) == std::vector<Skill>{Skill::Spirit, Skill::Mind});
	CHECK(knownSchools(pt, p.members[0]).empty());
	// A school's slots: its rows in the table's order, known or not.
	const std::vector<const SpellRow*> spirit = schoolSpells(t, Skill::Spirit);
	REQUIRE(spirit.size() >= 3);
	CHECK(spirit[0]->id == "see_life");
	CHECK(spirit[1]->id == "bless");
	CHECK(spirit[2]->id == "turn_undead");
	CHECK(statLine(t, pt, bruno, StatRow::QuickSpell).value == "None");
	bruno.quickSpell = "mind_blast";
	CHECK(statLine(t, pt, bruno, StatRow::QuickSpell).value == "Mind Blast");
}

TEST_CASE("a spell's info box, MM6's: the school, the mana, the text and a line per rank") {
	const PartyTables& pt = shipped().party;
	const SpellInfoBox bolt = spellInfoBox(pt, spell("fire_bolt"));
	CHECK(bolt.name == "Fire Bolt");
	CHECK(bolt.school == "Fire magic");
	CHECK(bolt.mana == "Mana 4");
	CHECK(bolt.ranks[0] == "Normal: 4 + 1 a level damage");
	CHECK(bolt.ranks[1] == "Expert: 6 + 1d3 a level damage");
	CHECK(bolt.ranks[3] == "Grandmaster: 8 + 1d3+1 a level damage, 4 times faster");
	const SpellInfoBox skin = spellInfoBox(pt, spell("stone_skin"));
	CHECK(skin.ranks[0] == "Normal: armour class +1 a level, lasts 1 hour a level, one character");
	CHECK(skin.ranks[1] == "Expert: armour class +1 a level, lasts 1 hour a level, the whole party");
	CHECK(spellInfoBox(pt, spell("sparks")).ranks[2].find("7 sparks") != std::string::npos);
	CHECK(
		spellInfoBox(pt, spell("heal")).ranks[3] ==
		"Grandmaster: 20 % of the maximum health + 15 + 4 a level health, one character"
	);
	CHECK(
		spellInfoBox(pt, spell("cure_weakness")).ranks[0] ==
		"Normal: weak for at most 15 minutes a level, one character"
	);
	CHECK(spellInfoBox(pt, spell("cure_weakness")).ranks[3].find("weak for any time") != std::string::npos);
	CHECK(spellInfoBox(pt, spell("steady_mind")).ranks[0] == "Normal: one character"); // no age limit
	CHECK(spellInfoBox(pt, spell("turn_undead")).ranks[0] == "Normal: lasts 1 hour + 5 minutes a level");
}

TEST_CASE("the spellbook's page: a 3 x 4 grid, the school's picture first, the bookmarks right, all above the bar") {
	const SpellbookLayout l = spellbookLayout(3);
	CHECK(l.page.within(ui::SPELLBOOK_PAGE));
	for (const ui::Rect& tab : l.tabs)
		CHECK(tab.within(ui::SPELLBOOK_PAGE));
	CHECK(l.cells[0].y > l.cells[3].y); // top down
	CHECK(l.cells[0].x < l.cells[1].x); // left to right
	CHECK(l.pictures[0].w == doctest::Approx(2.f * l.pictures[0].h));
	for (int i = 1; i < SPELLBOOK_CELLS; i++) {
		const auto k = static_cast<size_t>(i);
		CHECK(l.pictures[k].w == doctest::Approx(l.pictures[k].h)); // square
		CHECK(l.pictures[k].within(l.cells[k]));
		CHECK(l.names[k].y + l.names[k].h <= l.pictures[k].y + 0.01f); // the name under it
		CHECK(l.names[k].y >= ui::SCREEN_BOTTOM);
		const SpellbookHit hit = spellbookAt(l, l.pictures[k].cx(), l.pictures[k].cy());
		CHECK(hit.kind == SpellbookHit::Kind::Spell);
		CHECK(hit.index == i - 1);
	}
	CHECK(spellbookAt(l, l.tabs[2].cx(), l.tabs[2].cy()).kind == SpellbookHit::Kind::Tab);
	CHECK(spellbookAt(l, l.tabs[2].cx(), l.tabs[2].cy()).index == 2);
	CHECK(spellbookAt(l, l.quick.cx(), l.quick.cy()).kind == SpellbookHit::Kind::Quick);
	CHECK(spellbookAt(l, l.close.cx(), l.close.cy()).kind == SpellbookHit::Kind::Close);
	CHECK(spellbookAt(l, l.pictures[0].cx(), l.pictures[0].cy()).kind == SpellbookHit::Kind::School);
	CHECK(l.quick.y >= ui::SCREEN_BOTTOM);
}

TEST_CASE("a school holds at most SPELLBOOK_SLOTS spells: the grid's") {
	std::string text = "id\tname\tschool\tmana\trecovery\ttarget\teffect\ttext\n";
	for (int i = 0; i <= SPELLBOOK_SLOTS; i++)
		text += std::format("s{}\tS{}\tfire\t1\t2\tparty\tlight\tA light.\n", i, i);
	MapErrors errors("s.tsv");
	const std::vector<SpellRow> rows = parseSpells(text, errors);
	CHECK(rows.size() == SPELLBOOK_SLOTS);
	REQUIRE(errors.all().size() == 1);
	CHECK(errors.all()[0].find("the spellbook's grid holds 11") != std::string::npos);
}

TEST_CASE("magic-master-self: the quick key asks first for Way Home and Call Back, for no other effect") {
	CHECK(quickAsks(spell("way_home")));
	CHECK(quickAsks(spell("call_back")));
	CHECK_FALSE(quickAsks(spell("heal")));
	CHECK_FALSE(quickAsks(spell("fire_bolt")));
}

TEST_CASE("exploration-topics: the quick spell's caster is the selected one if ready, else the first ready one") {
	CHECK(quickCaster(2, {true, true, true, true}) == 2);
	CHECK(quickCaster(2, {false, true, false, true}) == 1); // in party order, not the one after the selected
	CHECK(quickCaster(0, {false, false, false, true}) == 3);
	CHECK(quickCaster(-1, {false, false, true, false}) == 2); // nobody selected
	CHECK(quickCaster(1, {false, false, false, false}) == -1);
}
