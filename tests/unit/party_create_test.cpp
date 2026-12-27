// The party creation screen (plan party-create): the preset, the points spent and given back within the ranges, the
// class change, the picks, the name, Accept refused with a reason, the layout and its clicks.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_create.h"
#include "../../src/world/map_lines.h"
#include "../../src/world/rule_names.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/party_tables.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace {

PartyTables shipped() {
	Paths::enterRootDir();
	std::vector<std::string> errors;
	std::optional<PartyTables> t = loadPartyTables(TABLES_DIR, errors);
	REQUIRE(t.has_value());
	return *t;
}

const CreationChoice& shownChoice(const PartyCreation& c) { return c.choices[static_cast<size_t>(c.member)]; }

} // namespace

TEST_CASE("party creation: the preset is the default party, Accept makes it at once") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	CHECK(c.choices[0].name == "Darius");
	CHECK(c.choices[3].classId == "sorcerer");
	CHECK(c.choices[2].portrait == 17); // party_default.tsv's portrait column
	CHECK(creationRefusals(t, c).empty());
	const std::optional<Party> party = acceptCreation(t, c);
	REQUIRE(party.has_value());
	const Party preset = defaultParty(t);
	for (size_t i = 0; i < PARTY_SIZE; i++) {
		CHECK(party->members[i].name == preset.members[i].name);
		CHECK(party->members[i].classId == preset.members[i].classId);
		CHECK(party->members[i].healthMax == preset.members[i].healthMax);
	}
}

TEST_CASE("party creation: the points left, a raise or a lowering allowed or refused") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	const ClassRow& warrior = *t.classRow("fighter");
	CHECK(pointsLeft(warrior, shownChoice(c).attributes) == 0);
	CHECK_FALSE(raiseAttribute(t, c, Attribute::Speed)); // no points left
	CHECK(c.refusal.find("No bonus points left") != std::string::npos);
	CHECK(lowerAttribute(t, c, Attribute::Might)); // a point back
	CHECK(pointsLeft(warrior, shownChoice(c).attributes) == 1);
	CHECK(raiseAttribute(t, c, Attribute::Speed));
	CHECK(shownChoice(c).attributes[static_cast<size_t>(Attribute::Speed)] == 13);
	// Down to the class's least, below the base: each point given back.
	int& intellect = c.choices[0].attributes[static_cast<size_t>(Attribute::Intellect)];
	while (intellect > warrior.attributes[static_cast<size_t>(Attribute::Intellect)].min)
		CHECK(lowerAttribute(t, c, Attribute::Intellect));
	CHECK_FALSE(lowerAttribute(t, c, Attribute::Intellect));
	CHECK(c.refusal == "intellect is at the class's least, 5");
	CHECK(pointsLeft(warrior, shownChoice(c).attributes) == 2);
	// Up to the class's most.
	c.choices[0].attributes[static_cast<size_t>(Attribute::Might)] = 30;
	CHECK_FALSE(raiseAttribute(t, c, Attribute::Might));
	CHECK(c.refusal == "might is at the class's most, 30");
}

TEST_CASE("party creation: a class change sets its bases and keeps the picks it allows") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 3; // Eglė, the sorcerer: air, identify item
	stepClass(t, c, 1); // the herbalist, after the sorcerer in classes.tsv
	const CreationChoice& egle = shownChoice(c);
	CHECK(egle.classId == "herbalist");
	const ClassRow& herbalist = *t.classRow("herbalist");
	for (int a = 0; a < ATTRIBUTES; a++)
		CHECK(egle.attributes[static_cast<size_t>(a)] == herbalist.attributes[static_cast<size_t>(a)].base);
	CHECK(egle.picks.size() == STARTING_SKILLS);
	CHECK(std::ranges::contains(egle.picks, Skill::IdentifyItem)); // on the herbalist's list too: kept
	CHECK(creationRefusals(t, c).empty());
	stepClass(t, c, 1); // past the last: the first
	CHECK(shownChoice(c).classId == "fighter");
	stepClass(t, c, -1);
	CHECK(shownChoice(c).classId == "herbalist");
	CHECK(creationClasses(t).size() == 5);
}

TEST_CASE("party creation: two picks at most, unpicked and picked again; Accept refused with a reason") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 1; // Rūta, the herbalist: body, identify item
	CHECK_FALSE(togglePick(t, c, Skill::Earth)); // two picked
	CHECK(c.refusal == "2 skills picked: take one back first");
	CHECK_FALSE(togglePick(t, c, Skill::Alchemy)); // a fixed one: not on the list
	CHECK(togglePick(t, c, Skill::Body)); // unpicked
	CHECK(shownChoice(c).picks == std::vector<Skill>{Skill::IdentifyItem});
	CHECK(creationRefusals(t, c) == std::vector<std::string>{"Rūta: skills: 1 picked, not 2"});
	CHECK_FALSE(acceptCreation(t, c).has_value());
	CHECK(c.refusal == "Rūta: skills: 1 picked, not 2");
	CHECK(togglePick(t, c, Skill::Earth));
	CHECK(acceptCreation(t, c).has_value());
}

TEST_CASE("party creation: the name typed, erased, at most NAME_LETTERS letters; none refuses Accept") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 2;
	for (int i = 0; i < 9; i++)
		eraseName(c);
	CHECK(shownChoice(c).name.empty());
	eraseName(c); // nothing left: no harm
	CHECK(creationRefusals(t, c) == std::vector<std::string>{"Character 3: name: none"});
	typeName(c, " Vy\xC4\x97tautas the Great and Wise"); // a leading space dropped, the Lithuanian letter kept
	CHECK(shownChoice(c).name == "Vyėtautas the "); // 14 letters, 15 bytes
	CHECK(shownChoice(c).name.size() == NAME_LETTERS + 1);
	CHECK(creationRefusals(t, c).empty());
	const std::optional<Party> party = acceptCreation(t, c);
	REQUIRE(party.has_value());
	CHECK(party->members[2].name == "Vyėtautas the"); // the trailing space trimmed
	c.choices[2].name = "Rasa ";
	CHECK(acceptCreation(t, c)->members[2].name == "Rasa");
}

TEST_CASE("party creation: the name field keeps the Lithuanian letters, counts letters, erases a whole letter") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 1;
	c.choices[1].name.clear();
	typeName(c, "\xC4\x97"); // ė
	CHECK(shownChoice(c).name == "ė");
	c.choices[1].name.clear();
	typeName(c, "ąčęėįšųūžĄČĘĖĮŠŲŪŽ"); // 18 letters, 2 bytes each: 14 fit
	CHECK(shownChoice(c).name == "ąčęėįšųūžĄČĘĖĮ");
	CHECK(shownChoice(c).name.size() == 2 * NAME_LETTERS);
	typeName(c, "x"); // full
	CHECK(shownChoice(c).name.size() == 2 * NAME_LETTERS);
	c.choices[1].name = "Eglė";
	eraseName(c);
	CHECK(shownChoice(c).name == "Egl");
	typeName(c, "é\xFF\xC4 ñ"); // letters the fonts do not type, a stray byte and a cut sequence: dropped, a space kept
	CHECK(shownChoice(c).name == "Egl ");
	c.choices[1].name = "ąž";
	eraseName(c);
	eraseName(c);
	CHECK(shownChoice(c).name.empty());
}

TEST_CASE("party creation (plan baltic-faces): the portrait steps the homeland's faces first, round all 24") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	Rng rng(1);
	// Rūta (a Herbalist: Baltic) from her Baltic face: the other Baltic ones, the Germanic and Slavic ones (plans
	// germanic-faces, slavic-faces), then the variety faces, then round.
	c.choices[1].portrait = 8;
	stepPortrait(t, c, 1, -1, rng);
	CHECK(c.choices[1].portrait == 7); // round the end: the last variety face
	stepPortrait(t, c, 1, 1, rng);
	CHECK(c.choices[1].portrait == 8);
	std::vector<int> seen;
	for (int i = 0; i < PORTRAITS; i++) {
		stepPortrait(t, c, 1, 1, rng);
		seen.push_back(c.choices[1].portrait);
	}
	CHECK(seen == std::vector{9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 0, 1, 2, 3, 4, 5, 6, 7, 8});
	c.choices[0].portrait = 5;
	c.choices[3].portrait = 5; // two share one
	stepPortrait(t, c, 3, 3, rng);
	CHECK(c.choices[3].portrait == 8); // past the variety face 7: round to the Baltic ones
	// A Germanic Missionary: the Germanic faces first, then the Baltic and the Slavic ones, then the variety faces; a
	// Slavic Hunter the Slavic ones first.
	const std::vector<int> germanic = portraitOrder(t, Homeland::Germanic);
	CHECK(std::vector(germanic.begin(), germanic.begin() + 6) == std::vector{16, 17, 18, 19, 8, 9});
	CHECK(germanic[12] == 20);
	CHECK(germanic.back() == 7);
	CHECK(portraitOrder(t, Homeland::Slavic).front() == 20);
	CHECK(portraitOrder(t, Homeland::Slavic)[4] == 8);
	CHECK(portraitOrder(t, Homeland::Baltic).size() == static_cast<size_t>(PORTRAITS));
}

// Plan portrait-sex-name: a portrait step sets the portrait's sex and draws a name of that sex, not a member's; the
// sex tile has no click.
TEST_CASE("portrait-sex-name: a portrait step sets the sex and draws a name of it, not another member's") {
	const PartyTables t = shipped();
	const auto isName = [&](const CreationChoice& m) { // of its sex and homeland (plan class-homelands)
		return std::ranges::any_of(t.names, [&](const NameRow& n) {
			return n.name == m.name && n.sex == m.sex && n.homeland == homelandOf(t, m);
		});
	};
	Rng rng(7);
	PartyCreation c = startCreation(t);
	for (int step = 0; step < 200; step++) {
		const int member = step % PARTY_SIZE;
		stepPortrait(t, c, member, 1, rng);
		const CreationChoice& m = c.choices[static_cast<size_t>(member)];
		CHECK(m.sex == t.portraits[static_cast<size_t>(m.portrait)].sex);
		CHECK(isName(m));
		for (int other = 0; other < PARTY_SIZE; other++)
			if (other != member)
				CHECK(c.choices[static_cast<size_t>(other)].name != m.name);
	}
	// Both sexes happened: a man's face is a Male, a woman's a Female (the sorcerer's card shows Sorcerer for both).
	c.choices[3].portrait = 3; // a woman
	stepPortrait(t, c, 3, 1, rng);
	CHECK(c.choices[3].portrait == 4);
	CHECK(c.choices[3].sex == Sex::Male);
	CHECK(className(*t.classRow("sorcerer"), c.choices[3].sex) == "Sorcerer");
	// The same seed gives the same names.
	PartyCreation a = startCreation(t), b = startCreation(t);
	Rng r1(3), r2(3);
	for (int i = 0; i < 10; i++) {
		stepPortrait(t, a, i % PARTY_SIZE, 1, r1);
		stepPortrait(t, b, i % PARTY_SIZE, 1, r2);
	}
	for (size_t i = 0; i < PARTY_SIZE; i++)
		CHECK(a.choices[i].name == b.choices[i].name);
	// The sex has no click: a point on its tile is no part.
	const PartyCreationLayout l = partyCreation(9);
	CHECK(creationAt(l, l.sex.cx(), l.sex.cy()).part == CreationPart::None);
}

TEST_CASE("party creation: the preset's sex is the portrait's, the names Rūta and Eglė") {
	const PartyTables t = shipped();
	const PartyCreation c = startCreation(t);
	CHECK(c.choices[1].name == "Rūta");
	CHECK(c.choices[3].name == "Eglė");
	for (const CreationChoice& m : c.choices)
		CHECK(m.sex == t.portraits[static_cast<size_t>(m.portrait)].sex);
	CHECK(c.choices[1].sex == Sex::Female);
	CHECK(c.choices[2].sex == Sex::Male);
}

TEST_CASE("party creation layout: every part on the page, none over another, each found by its click") {
	size_t longest = 0; // the most picks of a shipped class (crossbow-skill: the Fighter's twelve)
	const PartyTables t = shipped();
	for (const ClassRow* row : creationClasses(t))
		longest = std::max(longest, row->pickSkills.size());
	CHECK(longest >= 12);
	const PartyCreationLayout l = partyCreation(static_cast<int>(longest));
	std::vector<std::pair<ui::Rect, CreationHit>> parts;
	using P = CreationPart;
	for (int i = 0; i < PARTY_SIZE; i++) {
		const CreationCard& c = l.cards[static_cast<size_t>(i)];
		CHECK(c.card.within(l.page));
		CHECK(c.face.within(c.card));
		CHECK(c.prev.within(c.card));
		CHECK(c.next.within(c.card));
		CHECK(c.name.within(c.card));
		CHECK(c.line.within(c.card));
		CHECK_FALSE(c.card.overlaps(l.details));
		CHECK_FALSE(c.card.overlaps(l.title));
		parts.push_back({c.prev, {P::PortraitPrev, i}});
		parts.push_back({c.next, {P::PortraitNext, i}});
		parts.push_back({c.name, {P::Name, i}});
		parts.push_back({c.face, {P::Card, i}});
	}
	for (int a = 0; a < ATTRIBUTES; a++) {
		parts.push_back({l.attributes[static_cast<size_t>(a)].lower, {P::Lower, a}});
		parts.push_back({l.attributes[static_cast<size_t>(a)].raise, {P::Raise, a}});
	}
	for (size_t i = 0; i < l.picks.size(); i++)
		parts.push_back({l.picks[i], {P::Pick, static_cast<int>(i)}});
	parts.push_back({l.classPrev, {P::ClassPrev, -1}});
	parts.push_back({l.classNext, {P::ClassNext, -1}});
	parts.push_back({l.accept, {P::Accept, -1}});
	parts.push_back({l.reset, {P::Reset, -1}});
	for (size_t i = 0; i < parts.size(); i++) {
		const auto& [r, hit] = parts[i];
		CHECK(r.within(l.page));
		const CreationHit found = creationAt(l, r.cx(), r.cy());
		CHECK(found.part == hit.part);
		CHECK(found.index == hit.index);
		for (size_t j = i + 1; j < parts.size(); j++)
			if (parts[j].second.part != P::Card && hit.part != P::Card) // a card holds its parts
				CHECK_FALSE(r.overlaps(parts[j].first));
	}
	for (const ui::Rect& r :
		 {l.stats, l.refusal, l.points, l.skillsTitle, l.fixed, l.picksTitle, l.className, l.details})
		CHECK(r.within(l.page));
	for (const ui::Rect& r : l.picks)
		CHECK(r.within(l.details));
	CHECK(creationAt(l, 0.5f, 0.5f).part == P::None);
}

TEST_CASE("party creation clicks: a card shows its character, the name's field edits, Reset brings the preset") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	Rng rng(1);
	CHECK_FALSE(creationClick(t, c, {CreationPart::Name, 2}, rng).has_value());
	CHECK(c.member == 2);
	CHECK(c.editingName);
	CHECK_FALSE(creationClick(t, c, {CreationPart::None, -1}, rng).has_value()); // elsewhere: the editing ends
	CHECK_FALSE(c.editingName);
	creationClick(t, c, {CreationPart::ClassNext, -1}, rng);
	CHECK(c.choices[2].classId != "missionary");
	creationClick(t, c, {CreationPart::Reset, -1}, rng);
	CHECK(c.choices[2].classId == "missionary");
	CHECK(c.choices[2].sex == Sex::Male);
	creationClick(t, c, {CreationPart::PortraitNext, 0}, rng);
	CHECK(c.member == 0);
	CHECK(c.choices[0].portrait == 10); // party_default.tsv gives Darius 9: the next Baltic face, a man's
	CHECK(c.choices[0].sex == Sex::Male);
	CHECK(c.choices[0].name != "Darius"); // a new name each step
	creationClick(t, c, {CreationPart::Raise, 0}, rng); // no points left
	CHECK_FALSE(c.refusal.empty());
	creationClick(t, c, {CreationPart::Card, 1}, rng); // the next click clears it
	CHECK(c.refusal.empty());
	creationClick(t, c, {CreationPart::Pick, 0}, rng); // the herbalist's first pick, dagger: two picked already
	CHECK(c.refusal == "2 skills picked: take one back first");
	const std::optional<Party> party = creationClick(t, c, {CreationPart::Accept, -1}, rng);
	REQUIRE(party.has_value());
	CHECK(party->members[0].portrait == 10);
}

namespace {

bool hasError(const MapErrors& e, const std::string& part) {
	return std::ranges::any_of(e.all(), [&](const std::string& m) { return m.find(part) != std::string::npos; });
}

// A names.tsv with `count` names of each sex and homeland ("M0baltic", "F0baltic", ...) and the extra rows after them.
std::string namesText(int count, const std::string& extra) {
	std::string text = "name\tsex\thomeland\n";
	for (const char* homeland : HOMELAND_NAMES)
		for (int i = 0; i < count; i++)
			for (const char* sex : {"male", "female"})
				text += std::string(sex == std::string("male") ? "M" : "F") + std::to_string(i) + homeland + "\t" +
						sex + "\t" + homeland + "\n";
	return text + extra;
}

} // namespace

TEST_CASE("portraits.tsv and names.tsv: the shipped tables load, 24 portraits, names of both sexes") {
	const PartyTables t = shipped();
	REQUIRE(t.portraits.size() == static_cast<size_t>(PORTRAITS));
	CHECK(std::ranges::count(t.portraits, Sex::Female, &PortraitRow::sex) == 12);
	// 8 variety faces (no people), then 8 Baltic (plan baltic-faces), 4 Germanic (plan germanic-faces), 4 Slavic (plan
	// slavic-faces), each people's men first.
	const auto peopleOf = [](int i) -> std::optional<Homeland> {
		if (i < 8)
			return std::nullopt;
		return i < 16 ? Homeland::Baltic : i < 20 ? Homeland::Germanic : Homeland::Slavic;
	};
	for (int i = 0; i < PORTRAITS; i++)
		CHECK(t.portraits[static_cast<size_t>(i)].people == peopleOf(i));
	// The default party: Baltic faces for its Baltic members, a Germanic face for the Germanic Missionary.
	for (const CreationChoice& m : t.defaultParty)
		CHECK(
			t.portraits[static_cast<size_t>(m.portrait)].people ==
			(m.classId == "missionary" ? Homeland::Germanic : Homeland::Baltic)
		);
	for (const Sex sex : {Sex::Male, Sex::Female})
		CHECK(std::ranges::count_if(t.names, [&](const NameRow& n) { return n.sex == sex; }) >= 20);
	for (const NameRow& n : t.names)
		CHECK(utf8Letters(n.name).value_or(99) <= NAME_LETTERS);
}

TEST_CASE("table loader (plan portrait-sex-name): a bad sex, a too long name, invalid UTF-8 are refused") {
	MapErrors ok("n.tsv");
	CHECK(parseNames(namesText(6, ""), ok).size() == 36);
	CHECK(ok.all().empty());

	MapErrors badSex("n.tsv");
	parseNames(namesText(6, "Rasa\tboth\tbaltic\n"), badSex);
	CHECK(hasError(badSex, "'both' is not one of"));

	MapErrors tooLong("n.tsv");
	parseNames(namesText(6, "Ąžuolasąžuolasž\tmale\tbaltic\n"), tooLong); // 15 letters, 28 bytes
	CHECK(hasError(tooLong, "more than 14 letters"));
	MapErrors fits("n.tsv");
	parseNames(namesText(6, "Ąžuolasąžuolas\tmale\tbaltic\n"), fits); // 14 letters
	CHECK(fits.all().empty());

	MapErrors invalid("n.tsv");
	parseNames(
		namesText(
			6,
			"Ra\xFF"
			"sa\tfemale\tbaltic\n"
		),
		invalid
	);
	CHECK(hasError(invalid, "not valid UTF-8"));
	MapErrors cut("n.tsv");
	parseNames(namesText(6, "Ras\xC4\tfemale\tbaltic\n"), cut);
	CHECK(hasError(cut, "not valid UTF-8"));

	MapErrors untypable("n.tsv");
	parseNames(namesText(6, "René\tmale\tbaltic\n"), untypable);
	CHECK(hasError(untypable, "cannot type"));

	MapErrors few("n.tsv");
	parseNames(namesText(4, ""), few);
	CHECK(hasError(few, "too few male baltic names"));
	MapErrors twice("n.tsv"); // plan append-conflicts
	parseNames(namesText(6, "Rasa\tfemale\tbaltic\nRasa\tfemale\tbaltic\n"), twice);
	CHECK(hasError(twice, "'Rasa' again"));
	MapErrors badHomeland("n.tsv");
	parseNames(namesText(6, "Rasa\tfemale\tgaul\n"), badHomeland);
	CHECK(hasError(badHomeland, "'gaul' is not one of"));

	MapErrors sexes("p.tsv");
	std::string text = "portrait\tsex\tpeople\n";
	for (int i = 0; i < PORTRAITS; i++)
		text += std::to_string(i) + (i % 2 == 1 ? "\tfemale" : "\tmale") + (i == 2 ? "\tslavic\n" : "\t\n");
	const std::vector<PortraitRow> parsed = parsePortraits(text, sexes);
	CHECK(sexes.all().empty());
	CHECK(parsed.size() == static_cast<size_t>(PORTRAITS));
	CHECK(parsed[1].sex == Sex::Female);
	CHECK(parsed[2].people == Homeland::Slavic);
	CHECK_FALSE(parsed[1].people.has_value());
	MapErrors badPeople("p.tsv");
	parsePortraits("portrait\tsex\tpeople\n0\tmale\tgaul\n", badPeople);
	CHECK(hasError(badPeople, "'gaul' is not one of"));
	MapErrors badPortrait("p.tsv");
	parsePortraits(text + "3\tmale\n", badPortrait);
	CHECK(hasError(badPortrait, "3 again"));
	MapErrors missing("p.tsv");
	parsePortraits("portrait\tsex\n0\tmale\n", missing);
	CHECK(hasError(missing, "no row for portrait 1"));
	MapErrors badSexRow("p.tsv");
	parsePortraits("portrait\tsex\n0\tx\n", badSexRow);
	CHECK(hasError(badSexRow, "'x' is not one of"));
}

TEST_CASE("party creation (plan class-homelands): a homeland per class, the Fighter's picked; names by homeland") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	Rng rng(5);
	CHECK(homelandOf(t, c.choices[0]) == Homeland::Baltic); // Darius the Fighter: party_default.tsv's
	CHECK(homelandOf(t, c.choices[2]) == Homeland::Germanic); // Bruno the Missionary
	// A Missionary's portrait step draws a Germanic name; the homeland tile is refused.
	c.member = 2;
	for (int i = 0; i < 6; i++) {
		stepPortrait(t, c, 2, 2, rng); // 2, 4, 6, 0: the men
		const NameRow* row = nullptr;
		for (const NameRow& n : t.names)
			if (n.name == c.choices[2].name)
				row = &n;
		REQUIRE(row != nullptr);
		CHECK(row->homeland == Homeland::Germanic);
	}
	CHECK_FALSE(creationClick(t, c, {CreationPart::Homeland, -1}, rng).has_value());
	CHECK(c.refusal == "The Missionary is Germanic");
	// The Fighter's tile cycles Baltic, Germanic, Slavic; a Slavic Fighter draws a Slavic name.
	c.member = 0;
	creationClick(t, c, {CreationPart::Homeland, -1}, rng);
	CHECK(c.choices[0].homeland == Homeland::Germanic);
	CHECK(stepHomeland(t, c));
	CHECK(c.choices[0].homeland == Homeland::Slavic);
	stepPortrait(t, c, 0, 2, rng);
	CHECK(std::ranges::any_of(t.names, [&](const NameRow& n) {
		return n.name == c.choices[0].name && n.homeland == Homeland::Slavic;
	}));
	CHECK(stepHomeland(t, c));
	CHECK(c.choices[0].homeland == Homeland::Baltic);
	// A Hunter is Slavic: its own pick is ignored.
	c.member = 1;
	stepClass(t, c, 2);
	REQUIRE(c.choices[1].classId == "hunter");
	CHECK(homelandOf(t, c.choices[1]) == Homeland::Slavic);
	const std::optional<Party> made = acceptCreation(t, c);
	REQUIRE(made.has_value());
	CHECK(made->members[1].homeland == Homeland::Slavic);
	CHECK(made->members[2].homeland == Homeland::Germanic);
	// The tile is on the details field, beside the sex.
	const PartyCreationLayout l = partyCreation(4);
	CHECK(creationAt(l, l.homeland.cx(), l.homeland.cy()).part == CreationPart::Homeland);
	CHECK_FALSE(l.homeland.overlaps(l.sex));
}
