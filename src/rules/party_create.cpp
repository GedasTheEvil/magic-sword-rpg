#include "party_create.h"
#include "../core/utf8.h"
#include "../world/rule_names.h"
#include "class_row.h"
#include "party_tables.h"
#include <algorithm>
#include <format>

namespace {

CreationChoice& shown(PartyCreation& creation) { return creation.choices[static_cast<size_t>(creation.member)]; }

const ClassRow* shownClass(const PartyTables& tables, PartyCreation& creation) {
	return tables.classRow(shown(creation).classId);
}

} // namespace

PartyCreation startCreation(const PartyTables& tables) {
	PartyCreation creation;
	for (size_t i = 0; i < creation.choices.size() && i < tables.defaultParty.size(); i++)
		creation.choices[i] = tables.defaultParty[i];
	return creation;
}

std::vector<const ClassRow*> creationClasses(const PartyTables& tables) {
	std::vector<const ClassRow*> rows;
	for (const ClassRow& row : tables.classes)
		if (row.tier == 1)
			rows.push_back(&row);
	return rows;
}

void stepPortrait(const PartyTables& tables, PartyCreation& creation, int member, int delta, Rng& rng) {
	CreationChoice& c = creation.choices[static_cast<size_t>(member)];
	// Through the homeland's faces first, then the other peoples', then the variety faces (plan baltic-faces).
	const Homeland homeland = homelandOf(tables, c);
	const std::vector<int> order = portraitOrder(tables, homeland);
	if (order.empty())
		return;
	const int n = static_cast<int>(order.size());
	const auto at = std::ranges::find(order, c.portrait);
	const int from = at == order.end() ? 0 : static_cast<int>(at - order.begin());
	c.portrait = order[static_cast<size_t>(((from + delta) % n + n) % n)];
	c.sex = tables.portraits[static_cast<size_t>(c.portrait)].sex;
	// A name of the sex and homeland that no member has now (the member's own too: the name changes each step); all
	// of theirs when every one is taken.
	std::vector<const NameRow*> free, all;
	for (const NameRow& n : tables.names) {
		if (n.sex != c.sex || n.homeland != homeland)
			continue;
		all.push_back(&n);
		if (std::ranges::none_of(creation.choices, [&](const CreationChoice& m) { return m.name == n.name; }))
			free.push_back(&n);
	}
	const std::vector<const NameRow*>& pool = free.empty() ? all : free;
	if (!pool.empty())
		c.name = pool[static_cast<size_t>(rng.below(static_cast<int>(pool.size())))]->name;
}

void stepClass(const PartyTables& tables, PartyCreation& creation, int delta) {
	const std::vector<const ClassRow*> classes = creationClasses(tables);
	if (classes.empty())
		return;
	CreationChoice& c = shown(creation);
	const auto at = std::ranges::find_if(classes, [&](const ClassRow* r) { return r->id == c.classId; });
	const int n = static_cast<int>(classes.size());
	const int from = at == classes.end() ? 0 : static_cast<int>(at - classes.begin());
	const ClassRow& row = *classes[static_cast<size_t>(((from + delta) % n + n) % n)];
	c.classId = row.id;
	for (int a = 0; a < ATTRIBUTES; a++)
		c.attributes[static_cast<size_t>(a)] = row.attributes[static_cast<size_t>(a)].base;
	std::erase_if(c.picks, [&](Skill s) { return !std::ranges::contains(row.pickSkills, s); });
	for (Skill s : row.pickSkills)
		if (c.picks.size() < STARTING_SKILLS && !std::ranges::contains(c.picks, s))
			c.picks.push_back(s);
}

bool stepHomeland(const PartyTables& tables, PartyCreation& creation) {
	const ClassRow* row = shownClass(tables, creation);
	if (row == nullptr)
		return false;
	if (row->homeland.has_value()) {
		creation.refusal = std::format("The {} is {}", row->name, homelandName(*row->homeland));
		return false;
	}
	Homeland& homeland = shown(creation).homeland;
	homeland = static_cast<Homeland>((static_cast<int>(homeland) + 1) % HOMELANDS);
	return true;
}

bool raiseAttribute(const PartyTables& tables, PartyCreation& creation, Attribute a) {
	const ClassRow* row = shownClass(tables, creation);
	if (row == nullptr)
		return false;
	int& value = shown(creation).attributes[static_cast<size_t>(a)];
	const AttributeRange& range = row->attributes[static_cast<size_t>(a)];
	if (value >= range.max) {
		creation
			.refusal = std::format("{} is at the class's most, {}", ATTRIBUTE_NAMES[static_cast<size_t>(a)], range.max);
		return false;
	}
	if (pointsLeft(*row, shown(creation).attributes) <= 0) {
		creation.refusal = "No bonus points left: lower another attribute first";
		return false;
	}
	value++;
	return true;
}

bool lowerAttribute(const PartyTables& tables, PartyCreation& creation, Attribute a) {
	const ClassRow* row = shownClass(tables, creation);
	if (row == nullptr)
		return false;
	int& value = shown(creation).attributes[static_cast<size_t>(a)];
	const AttributeRange& range = row->attributes[static_cast<size_t>(a)];
	if (value <= range.min) {
		creation.refusal = std::format(
			"{} is at the class's least, {}",
			ATTRIBUTE_NAMES[static_cast<size_t>(a)],
			range.min
		);
		return false;
	}
	value--;
	return true;
}

bool togglePick(const PartyTables& tables, PartyCreation& creation, Skill skill) {
	const ClassRow* row = shownClass(tables, creation);
	CreationChoice& c = shown(creation);
	if (row == nullptr || !std::ranges::contains(row->pickSkills, skill))
		return false;
	if (std::erase(c.picks, skill) > 0)
		return true;
	if (c.picks.size() >= STARTING_SKILLS) {
		creation.refusal = std::format("{} skills picked: take one back first", STARTING_SKILLS);
		return false;
	}
	c.picks.push_back(skill);
	return true;
}

void typeName(PartyCreation& creation, std::string_view text) {
	std::string& name = shown(creation).name;
	const std::string copy(text); // NUL-terminated for the reader
	size_t letters = utf8Letters(name).value_or(name.size());
	for (size_t at = 0; at < copy.size() && letters < NAME_LETTERS;) {
		const Decoded d = decodeUtf8(copy.c_str() + at);
		const bool bad = d.codePoint == 0xFFFD && d.length == 1;
		if (!bad && isNameLetter(d.codePoint) && (d.codePoint != ' ' || !name.empty())) {
			name.append(copy, at, static_cast<size_t>(d.length));
			letters++;
		}
		at += static_cast<size_t>(d.length);
	}
}

void eraseName(PartyCreation& creation) {
	std::string& name = shown(creation).name;
	while (!name.empty() && (static_cast<unsigned char>(name.back()) & 0xC0U) == 0x80U) // a letter's continuation bytes
		name.pop_back();
	if (!name.empty())
		name.pop_back();
}

std::vector<std::string> creationRefusals(const PartyTables& tables, const PartyCreation& creation) {
	std::vector<std::string> refusals;
	for (size_t i = 0; i < creation.choices.size(); i++) {
		const CreationChoice& c = creation.choices[i];
		const bool named = c.name.find_first_not_of(' ') != std::string::npos;
		const std::string who = named ? c.name : std::format("Character {}", i + 1);
		for (const std::string& e : creationErrors(tables, c))
			refusals.push_back(who + ": " + e);
	}
	return refusals;
}

std::optional<Party> acceptCreation(const PartyTables& tables, PartyCreation& creation) {
	if (const std::vector<std::string> refusals = creationRefusals(tables, creation); !refusals.empty()) {
		creation.refusal = refusals.front();
		return std::nullopt;
	}
	Party party;
	for (size_t i = 0; i < party.members.size(); i++) {
		CreationChoice c = creation.choices[i];
		while (c.name.ends_with(' '))
			c.name.pop_back();
		party.members[i] = createCharacter(tables, c);
	}
	party.gold = START_GOLD; // plan knowledge-per-person; the knowledge comes with each character
	creation.refusal.clear();
	return party;
}

// --- Layout ---

PartyCreationLayout partyCreation(int pickCount) {
	PartyCreationLayout l;
	l.page = {2.f, 2.f, 156.f, 96.f};
	l.title = {6.f, 89.f, 148.f, 6.f};
	constexpr float CARD_W = 35.5f, CARD_GAP = 2.f, CARD_Y = 57.f, CARD_H = 30.f, FACE = 17.f;
	for (int i = 0; i < PARTY_SIZE; i++) {
		CreationCard& c = l.cards[static_cast<size_t>(i)];
		c.card = {6.f + static_cast<float>(i) * (CARD_W + CARD_GAP), CARD_Y, CARD_W, CARD_H};
		c.face = {c.card.cx() - FACE / 2, c.card.y + c.card.h - 1.5f - FACE, FACE, FACE};
		c.prev = {c.face.x - 6.f, c.face.cy() - 3.f, 4.5f, 6.f};
		c.next = {c.face.x + c.face.w + 1.5f, c.face.cy() - 3.f, 4.5f, 6.f};
		c.name = {c.card.x + 2.f, 62.5f, c.card.w - 4.f, 5.f};
		c.line = {c.card.x + 1.f, 58.f, c.card.w - 2.f, 4.f};
	}
	l.details = {6.f, 5.f, 148.f, 50.f};
	// Left: the class, the sex, health and mana, the refusal, Accept and Reset.
	l.classPrev = {9.f, 48.f, 5.f, 5.f};
	l.className = {15.f, 48.f, 32.f, 5.f};
	l.classNext = {48.f, 48.f, 5.f, 5.f};
	l.sex = {9.f, 41.5f, 21.f, 5.f};
	l.homeland = {32.f, 41.5f, 21.f, 5.f};
	l.stats = {9.f, 32.f, 44.f, 8.f};
	l.refusal = {9.f, 16.f, 44.f, 14.f};
	l.accept = {9.f, 7.5f, 21.f, 7.f};
	l.reset = {32.f, 7.5f, 21.f, 7.f};
	// Middle: the points left and the attributes.
	l.points = {57.f, 48.f, 44.f, 5.f};
	for (int a = 0; a < ATTRIBUTES; a++) {
		const float y = 42.f - 6.4f * static_cast<float>(a);
		CreationAttributeRow& r = l.attributes[static_cast<size_t>(a)];
		r.row = {57.f, y, 44.f, 5.f};
		r.lower = {76.f, y, 5.f, 5.f};
		r.value = {81.5f, y, 7.f, 5.f};
		r.raise = {89.f, y, 5.f, 5.f};
	}
	// Right: the skills, the fixed ones, the picks.
	l.skillsTitle = {105.f, 48.f, 46.f, 5.f};
	l.fixed = {105.f, 38.5f, 46.f, 8.5f};
	l.picksTitle = {105.f, 33.f, 46.f, 4.5f};
	// Two columns; a long list's rows (the Fighter's twelve, plan crossbow-skill) closer together.
	constexpr float PICKS_TOP = 32.1f, PICKS_H = 25.2f, ROW = 5.2f, ROW_GAP = 0.6f;
	const float pitch = std::min(ROW, PICKS_H / static_cast<float>(std::max(1, (pickCount + 1) / 2)));
	for (int i = 0; i < pickCount; i++) {
		const int column = i % 2, row = i / 2;
		l.picks.push_back(
			{105.f + static_cast<float>(column) * 23.5f,
			 PICKS_TOP - pitch * static_cast<float>(row + 1) + ROW_GAP,
			 22.5f,
			 pitch - ROW_GAP}
		);
	}
	return l;
}

CreationHit creationAt(const PartyCreationLayout& layout, float x, float y) {
	using P = CreationPart;
	for (int i = 0; i < PARTY_SIZE; i++) {
		const CreationCard& c = layout.cards[static_cast<size_t>(i)];
		if (c.prev.contains(x, y))
			return {P::PortraitPrev, i};
		if (c.next.contains(x, y))
			return {P::PortraitNext, i};
		if (c.name.contains(x, y))
			return {P::Name, i};
		if (c.card.contains(x, y))
			return {P::Card, i};
	}
	for (int a = 0; a < ATTRIBUTES; a++) {
		const CreationAttributeRow& r = layout.attributes[static_cast<size_t>(a)];
		if (r.lower.contains(x, y))
			return {P::Lower, a};
		if (r.raise.contains(x, y))
			return {P::Raise, a};
	}
	for (size_t i = 0; i < layout.picks.size(); i++)
		if (layout.picks[i].contains(x, y))
			return {P::Pick, static_cast<int>(i)};
	const std::pair<const ui::Rect*, P> buttons[] = {
		{&layout.classPrev, P::ClassPrev},
		{&layout.classNext, P::ClassNext},
		{&layout.homeland, P::Homeland},
		{&layout.accept, P::Accept},
		{&layout.reset, P::Reset},
	};
	for (const auto& [r, part] : buttons)
		if (r->contains(x, y))
			return {part, -1};
	return {};
}

std::optional<Party> creationClick(const PartyTables& tables, PartyCreation& creation, CreationHit hit, Rng& rng) {
	using P = CreationPart;
	creation.editingName = hit.part == P::Name;
	creation.refusal.clear();
	switch (hit.part) {
	case P::None:
		break;
	case P::Card:
	case P::Name:
		creation.member = hit.index;
		break;
	case P::PortraitPrev:
	case P::PortraitNext:
		creation.member = hit.index;
		stepPortrait(tables, creation, hit.index, hit.part == P::PortraitNext ? 1 : -1, rng);
		break;
	case P::ClassPrev:
	case P::ClassNext:
		stepClass(tables, creation, hit.part == P::ClassNext ? 1 : -1);
		break;
	case P::Homeland:
		stepHomeland(tables, creation);
		break;
	case P::Lower:
		lowerAttribute(tables, creation, static_cast<Attribute>(hit.index));
		break;
	case P::Raise:
		raiseAttribute(tables, creation, static_cast<Attribute>(hit.index));
		break;
	case P::Pick:
		if (const ClassRow* row = shownClass(tables, creation);
			row != nullptr && hit.index >= 0 && hit.index < static_cast<int>(row->pickSkills.size()))
			togglePick(tables, creation, row->pickSkills[static_cast<size_t>(hit.index)]);
		break;
	case P::Accept:
		return acceptCreation(tables, creation);
	case P::Reset:
		if (static_cast<size_t>(creation.member) < tables.defaultParty.size())
			shown(creation) = tables.defaultParty[static_cast<size_t>(creation.member)];
		break;
	}
	return std::nullopt;
}
