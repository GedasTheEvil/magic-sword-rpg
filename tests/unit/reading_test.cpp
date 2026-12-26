// Reading (plan letters-runes, src/rules/reading.h): letters and the tongue for a book in letters, rune lore for the
// rune staves, cloths and stones, each reader's own; the info box's text by reader; learning a spell only from what
// the learner reads; a new caster's first spell; the rune signs' table (rune_signs.tsv) and the items' signs. On the
// shipped tables.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/character.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/magic.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/reading.h"
#include "../../src/world/tables.h"
#include "../../src/world/rule_names.h"
#include "../../src/world/item_row.h"
#include <algorithm>
#include <string>
#include <vector>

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

const ItemRow& item(std::string_view id) {
	const ItemRow* row = shipped().tables.item(id);
	REQUIRE_MESSAGE(row != nullptr, std::string(id));
	return *row;
}

// The default party: Darius (0) and Rūta (1) and Eglė (3) Baltic, rune lore and no letters; Bruno (2) the Germanic
// Missionary, letters and (a missionary's) Latin, no rune lore.
Party party() {
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		updateMaxima(shipped().tables, shipped().party, c);
	return p;
}

void forget(Character& c, std::string_view id) { std::erase(c.awards, std::string(id)); }

std::vector<ItemRow> parse(const std::string& text, std::vector<std::string>& errors) {
	MapErrors e("books.tsv");
	std::vector<ItemRow> rows = parseItems(text, ItemKind::Book, e);
	errors = e.all();
	return rows;
}

} // namespace

TEST_CASE("reading: letters and the tongue for a book in letters, rune lore for runes, nothing for the rest") {
	const PartyTables& pt = shipped().party;
	const Party p = party();
	const Character &darius = p.members[0], &bruno = p.members[2], &egle = p.members[3];
	CHECK(canRead(egle, item("prayer_book")) == ReadCheck::NoLetters);
	CHECK(
		readRefusal(pt, egle, item("prayer_book"), ReadCheck::NoLetters) ==
		"Eglė cannot read this: it needs Letters and Latin"
	);
	CHECK(canRead(egle, item("rune_staff")) == ReadCheck::Ok);
	CHECK(canRead(egle, item("rune_torchlight")) == ReadCheck::Ok);
	CHECK(canRead(darius, item("order_letter")) == ReadCheck::NoLetters);
	CHECK(canRead(bruno, item("prayer_book")) == ReadCheck::Ok);
	CHECK(canRead(bruno, item("order_letter")) == ReadCheck::Ok);
	CHECK(canRead(bruno, item("rune_staff")) == ReadCheck::NoRuneLore);
	CHECK(
		readRefusal(pt, bruno, item("painted_cloth"), ReadCheck::NoRuneLore) ==
		"Bruno cannot read this: it needs Rune lore"
	);
	CHECK(canRead(darius, item("note_herb_woman")) == ReadCheck::Ok); // no script: anyone
	// Letters without the tongue: a clerk of the Order who knows no Latin.
	Character clerk = bruno;
	forget(clerk, "latin");
	CHECK(canRead(clerk, item("prayer_book")) == ReadCheck::NoTongue);
	CHECK(readRefusal(pt, clerk, item("prayer_book"), ReadCheck::NoTongue) == "Bruno cannot read this: it needs Latin");
	CHECK(canRead(clerk, item("order_letter")) == ReadCheck::Ok);
	// Learned: Eglė reads it once she knows letters and Latin.
	Character scholar = egle;
	scholar.awards.emplace_back("letters");
	CHECK(canRead(scholar, item("prayer_book")) == ReadCheck::NoTongue);
	scholar.awards.emplace_back("latin");
	CHECK(canRead(scholar, item("prayer_book")) == ReadCheck::Ok);
}

TEST_CASE("the info box by reader: the text to one who reads it, why not to the rest; another reader does not help") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	const Party p = party();
	const auto reads = [&](const char* id, const Character* reader) {
		return itemInfoBox(t, pt, Item{id}, reader).reading;
	};
	const auto teaches = [&](const char* id, const Character* reader, const char* line) {
		return std::ranges::contains(itemInfoBox(t, pt, Item{id}, reader).lines, line);
	};
	const std::string prayer = "Morning prayer.";
	const std::vector<std::string> bruno = reads("prayer_book", &p.members[2]); // Bruno reads it...
	REQUIRE(bruno.size() == 3);
	CHECK(bruno[0].starts_with(prayer));
	CHECK( // ...Eglė, in the same party, not
		reads("prayer_book", &p.members[3]) ==
		std::vector<std::string>{"Eglė cannot read this: it needs Letters and Latin"}
	);
	CHECK(reads("rune_staff", &p.members[3]).at(0).starts_with("The sun over the house."));
	CHECK(reads("rune_staff", &p.members[2]) == std::vector<std::string>{"Bruno cannot read this: it needs Rune lore"});
	// A spell's item: what it teaches only to one who reads it.
	CHECK(teaches("rune_fire_bolt", &p.members[3], "Teaches: Fire Bolt"));
	CHECK_FALSE(teaches("rune_fire_bolt", &p.members[2], "Teaches: Fire Bolt"));
	CHECK(teaches("book_bless", &p.members[2], "Teaches: Bless"));
	CHECK(reads("prayer_book", nullptr).at(0).starts_with(prayer)); // no reader: as one who reads all
}

TEST_CASE("learning a spell: only from a book or stone the learner reads") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	Party p = party();
	Character& egle = p.members[3];
	const ItemRow& book = item("book_fire_bolt");
	CHECK(canLearn(t, egle, book) == SpellLearnCheck::CannotRead);
	const Learn no = learnSpell(t, pt, egle, book);
	CHECK_FALSE(no.learned);
	CHECK(no.text == "Eglė cannot read this: it needs Letters and Latin");
	CHECK(canLearn(t, egle, item("rune_fire_bolt")) == SpellLearnCheck::Ok);
	egle.awards.emplace_back("letters");
	egle.awards.emplace_back("latin");
	CHECK(learnSpell(t, pt, egle, book).learned);
	// Bruno reads the Latin books, not the stones.
	Character& bruno = p.members[2];
	CHECK(canLearn(t, bruno, item("book_bless")) == SpellLearnCheck::Ok);
	bruno.skills[static_cast<size_t>(Skill::Body)].level = 1;
	CHECK(canLearn(t, bruno, item("rune_first_aid")) == SpellLearnCheck::CannotRead);
	CHECK(canLearn(t, bruno, item("book_first_aid")) == SpellLearnCheck::Ok);
	// The skill first: no skill says so, whatever the script.
	CHECK(canLearn(t, bruno, item("rune_fire_bolt")) == SpellLearnCheck::NoSkill);
}

TEST_CASE("a new caster's first spell: an item it reads; reading none, the spell known from the start") {
	const Tables& t = shipped().tables;
	const PartyTables& pt = shipped().party;
	const auto carries = [](const Character& c, const char* id) {
		return std::ranges::any_of(c.inventory.items(), [&](const PlacedItem& i) { return i.item.id == id; });
	};
	std::vector<std::string> errors;
	Party p = defaultParty(pt);
	giveStartingItems(t, pt, TABLES_DIR, MEDIA_DIR, p, errors);
	CHECK(errors.empty());
	CHECK(carries(p.members[3], "rune_torchlight")); // Eglė reads runes
	CHECK(carries(p.members[2], "book_see_life")); // Bruno, a missionary, reads Latin
	CHECK(p.members[3].spells.empty());
	// One who reads neither (as a Slavic Hunter): no item, the spell known.
	Party q = defaultParty(pt);
	forget(q.members[3], "rune_lore");
	giveStartingItems(t, pt, TABLES_DIR, MEDIA_DIR, q, errors);
	CHECK_FALSE(carries(q.members[3], "rune_torchlight"));
	CHECK_FALSE(carries(q.members[3], "book_torchlight"));
	CHECK(std::ranges::contains(q.members[3].spells, "torchlight"));
	CHECK(std::ranges::contains(q.members[3].spells, "far_sight"));
}

TEST_CASE("the rune signs: the table loads, nature dominant, every item's signs in it, a stone's own sign centred") {
	const Tables& t = shipped().tables;
	REQUIRE(t.runeSigns.size() >= 16);
	const auto borrowed = std::ranges::count(t.runeSigns, RuneOrigin::Borrowed, &RuneSignRow::origin);
	CHECK(borrowed >= 1);
	CHECK(borrowed * RUNE_BORROWED_PER <= std::ssize(t.runeSigns)); // at most one in five
	CHECK(t.runeSign("fire") >= 0);
	CHECK(t.runeSign("dragon") == -1);
	for (const ItemRow& i : t.items) {
		CAPTURE(i.id);
		CHECK((i.script == Script::Runes) == (i.kind == ItemKind::Rune || !i.signs.empty()));
		for (const RuneMark& m : i.signs)
			CHECK(t.runeSign(m.id) >= 0);
		if (i.kind != ItemKind::Rune)
			continue;
		// A rune stone: one dominant sign, centred.
		REQUIRE(i.signs.size() % 2 == 1);
		CHECK(std::ranges::count(i.signs, true, &RuneMark::big) == 1);
		CHECK(i.signs[i.signs.size() / 2].big);
	}
	CHECK(item("rune_torchlight").signs[1] == RuneMark{"fire", true});
	// The staff: mostly nature, a borrowed letter or two.
	const std::vector<RuneMark>& staff = item("rune_staff").signs;
	const auto staffBorrowed = std::ranges::count_if(staff, [&](const RuneMark& m) {
		return t.runeSigns[static_cast<size_t>(t.runeSign(m.id))].origin == RuneOrigin::Borrowed;
	});
	CHECK(staffBorrowed >= 1);
	CHECK(staffBorrowed * 2 < std::ssize(staff));
	// The spell books are in Latin letters.
	for (const ItemRow& i : t.items)
		if (i.kind == ItemKind::Book && !i.teaches.empty()) {
			CAPTURE(i.id);
			CHECK(i.script == Script::Letters);
			CHECK(i.tongue == "latin");
		}
}

TEST_CASE("the real Baltic folk signs (plan baltic-folk-signs): ten groups after the old 22, each sign its file") {
	const Tables& t = shipped().tables;
	REQUIRE(t.runeSigns.size() == 70);
	CHECK(t.runeSign("odd_eye") == 21); // the old signs keep their rows
	CHECK(t.runeSign("sun_disc") == 22);
	CHECK(t.runeSign("winds_rosette") == 69);
	// Five a group, rain four; the fire's fourth is the ugniavijas, named alone.
	for (const std::string_view group :
		 {"sun", "moon", "star", "light", "fire", "sky", "land", "time", "rain", "winds"}) {
		CAPTURE(group);
		const auto members = std::ranges::count_if(t.runeSigns, [&](const RuneSignRow& r) {
			return r.id.starts_with(std::string(group) + "_");
		});
		CHECK(members == (group == "fire" ? 3 : group == "rain" ? 4 : 5));
	}
	CHECK(t.runeSign("ugniavijas") >= 0); // the user's corrected form, the fire group's fifth
	// Each row its file, each file its row; a missing or stray one is an error.
	std::vector<std::string> ok;
	checkTableFiles(t, "t", MEDIA_DIR, ok);
	CHECK(ok.empty());
	Tables few;
	few.runeSigns = {{.id = "sun", .line = 8}, {.id = "no_such_sign", .line = 9}};
	std::vector<std::string> missing;
	checkTableFiles(few, "t", MEDIA_DIR, missing);
	CHECK(std::ranges::any_of(missing, [](const std::string& e) {
		return e.starts_with("t/rune_signs.tsv:9: no file ") && e.contains("no_such_sign.png");
	}));
	CHECK(std::ranges::any_of(missing, [](const std::string& e) {
		return e.starts_with("t/rune_signs.tsv:9: no row for ") && e.contains("moon_boat.png");
	}));
}

TEST_CASE("rune_signs.tsv: more than one borrowed sign in five is an error") {
	std::string text = "id\tmeaning\torigin\n";
	for (int i = 0; i < 4; i++)
		text += "n" + std::to_string(i) + "\tsome\tnature\n";
	text += "b0\ta letter\tborrowed\n";
	MapErrors ok("rune_signs.tsv");
	CHECK(parseRuneSigns(text, ok).size() == 5);
	CHECK(ok.empty());
	text += "b1\ta letter\tborrowed\n";
	MapErrors bad("rune_signs.tsv");
	CHECK(parseRuneSigns(text, bad).size() == 6);
	REQUIRE(bad.all().size() == 1);
	CHECK(bad.all()[0].contains("2 of 6 signs are borrowed"));
}

TEST_CASE("books.tsv: letters need a tongue, runes their signs, neither without its script") {
	const std::string head = "id\tname\ttext\tscript\ttongue\tsigns\n";
	std::vector<std::string> errors;
	CHECK(parse(head + "a\tA\tt\tletters\tlatin\t\n", errors).size() == 1);
	CHECK(errors.empty());
	CHECK(
		parse(head + "a\tA\tt\trunes\t\t+sun tree\n", errors).front().signs ==
		std::vector<RuneMark>{{"sun", true}, {"tree", false}}
	);
	CHECK(errors.empty());
	CHECK(parse(head + "a\tA\tt\tletters\t\t\n", errors).empty());
	CHECK(errors.at(0).contains("needs its tongue"));
	CHECK(parse(head + "a\tA\tt\trunes\t\t\n", errors).empty());
	CHECK(errors.at(0).contains("needs its signs"));
	CHECK(parse(head + "a\tA\tt\t\tlatin\t\n", errors).empty());
	CHECK(errors.at(0).contains("only a book in letters"));
	CHECK(parse(head + "a\tA\tt\tletters\tlatin\tsun\n", errors).empty());
	CHECK(errors.at(0).contains("only an item in runes"));
	CHECK(parse(head + "a\tA\tt\trunes\t\tsun ++x\n", errors).empty());
	CHECK(errors.at(0).contains("is not sign ids"));
	CHECK(parseRuneMarks("  ") == std::nullopt);
}
