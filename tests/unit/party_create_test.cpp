// The party creation screen (plan party-create): the preset, the points spent and given back within the ranges, the
// class change, the picks, the name, Accept refused with a reason, the layout and its clicks.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/party_create.h"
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
	CHECK(c.choices[3].classId == "witch");
	CHECK(c.choices[2].portrait == 2); // party_default.tsv's portrait column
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
	const ClassRow& warrior = *t.classRow("warrior");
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
	c.member = 3; // Egle, the witch: air, identify item
	stepClass(t, c, 1); // the herbalist, after the witch in classes.tsv
	const CreationChoice& egle = shownChoice(c);
	CHECK(egle.classId == "herbalist");
	const ClassRow& herbalist = *t.classRow("herbalist");
	for (int a = 0; a < ATTRIBUTES; a++)
		CHECK(egle.attributes[static_cast<size_t>(a)] == herbalist.attributes[static_cast<size_t>(a)].base);
	CHECK(egle.picks.size() == STARTING_SKILLS);
	CHECK(std::ranges::contains(egle.picks, Skill::IdentifyItem)); // on the herbalist's list too: kept
	CHECK(creationRefusals(t, c).empty());
	stepClass(t, c, 1); // past the last: the first
	CHECK(shownChoice(c).classId == "warrior");
	stepClass(t, c, -1);
	CHECK(shownChoice(c).classId == "herbalist");
	CHECK(creationClasses(t).size() == 5);
}

TEST_CASE("party creation: two picks at most, unpicked and picked again; Accept refused with a reason") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 1; // Ruta, the herbalist: body, foraging
	CHECK_FALSE(togglePick(t, c, Skill::Earth)); // two picked
	CHECK(c.refusal == "2 skills picked: take one back first");
	CHECK_FALSE(togglePick(t, c, Skill::Alchemy)); // a fixed one: not on the list
	CHECK(togglePick(t, c, Skill::Body)); // unpicked
	CHECK(shownChoice(c).picks == std::vector<Skill>{Skill::Foraging});
	CHECK(creationRefusals(t, c) == std::vector<std::string>{"Ruta: skills: 1 picked, not 2"});
	CHECK_FALSE(acceptCreation(t, c).has_value());
	CHECK(c.refusal == "Ruta: skills: 1 picked, not 2");
	CHECK(togglePick(t, c, Skill::Earth));
	CHECK(acceptCreation(t, c).has_value());
}

TEST_CASE("party creation: the name typed, erased, at most NAME_LETTERS letters; none refuses Accept") {
	const PartyTables t = shipped();
	PartyCreation c = startCreation(t);
	c.member = 2;
	for (int i = 0; i < 8; i++)
		eraseName(c);
	CHECK(shownChoice(c).name.empty());
	eraseName(c); // nothing left: no harm
	CHECK(creationRefusals(t, c) == std::vector<std::string>{"Character 3: name: none"});
	typeName(c, " Vy\xC4\x97tautas the Great and Wise"); // a leading space and a non-ASCII letter dropped
	CHECK(shownChoice(c).name == "Vytautas the G");
	CHECK(shownChoice(c).name.size() == NAME_LETTERS);
	CHECK(creationRefusals(t, c).empty());
	const std::optional<Party> party = acceptCreation(t, c);
	REQUIRE(party.has_value());
	CHECK(party->members[2].name == "Vytautas the G");
	c.choices[2].name = "Rasa ";
	CHECK(acceptCreation(t, c)->members[2].name == "Rasa"); // the trailing space trimmed
}

TEST_CASE("party creation: the portrait steps round the 8, any member any one") {
	PartyCreation c;
	stepPortrait(c, 1, -1);
	CHECK(c.choices[1].portrait == PORTRAITS - 1);
	stepPortrait(c, 1, 1);
	CHECK(c.choices[1].portrait == 0);
	c.choices[0].portrait = 5;
	c.choices[3].portrait = 5; // two share one
	stepPortrait(c, 3, 3);
	CHECK(c.choices[3].portrait == 0);
}

TEST_CASE("party creation layout: every part on the page, none over another, each found by its click") {
	const PartyCreationLayout l = partyCreation(9);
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
	parts.push_back({l.sex, {P::Sex, -1}});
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
	CHECK_FALSE(creationClick(t, c, {CreationPart::Name, 2}).has_value());
	CHECK(c.member == 2);
	CHECK(c.editingName);
	CHECK_FALSE(creationClick(t, c, {CreationPart::Sex, -1}).has_value()); // elsewhere: the editing ends
	CHECK_FALSE(c.editingName);
	CHECK(c.choices[2].sex == Sex::Female);
	creationClick(t, c, {CreationPart::ClassNext, -1});
	CHECK(c.choices[2].classId != "seer");
	creationClick(t, c, {CreationPart::Reset, -1});
	CHECK(c.choices[2].classId == "seer");
	CHECK(c.choices[2].sex == Sex::Male);
	creationClick(t, c, {CreationPart::PortraitNext, 0});
	CHECK(c.member == 0);
	CHECK(c.choices[0].portrait == 5); // party_default.tsv gives Darius 4
	creationClick(t, c, {CreationPart::Raise, 0}); // no points left
	CHECK_FALSE(c.refusal.empty());
	creationClick(t, c, {CreationPart::Card, 1}); // the next click clears it
	CHECK(c.refusal.empty());
	creationClick(t, c, {CreationPart::Pick, 0}); // the herbalist's first pick, dagger: two picked already
	CHECK(c.refusal == "2 skills picked: take one back first");
	const std::optional<Party> party = creationClick(t, c, {CreationPart::Accept, -1});
	REQUIRE(party.has_value());
	CHECK(party->members[0].portrait == 5);
}
