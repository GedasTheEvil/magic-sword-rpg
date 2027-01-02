// The party's notes (plan party-notes): who reads them, the three sections' lines, what is noted and what is not, the
// parts of a town, the saves. On the shipped tables, talk files and regions.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/rules/awards.h"
#include "../../src/rules/character_screen.h"
#include "../../src/rules/class_row.h"
#include "../../src/rules/notes.h"
#include "../../src/rules/notes_screen.h"
#include "../../src/rules/party_tables.h"
#include "../../src/rules/quest_row.h"
#include "../../src/rules/quests.h"
#include "../../src/rules/save_game.h"
#include "../../src/rules/turns.h"
#include "../../src/world/item_row.h"
#include "../../src/world/links.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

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

Party partyWithout() { // nobody knows anything, nothing done
	Party p = defaultParty(shipped().party);
	for (Character& c : p.members)
		c.awards.clear();
	p.quests.clear();
	return p;
}

std::vector<std::string> texts(const Party& p, NotesTab tab) {
	std::vector<std::string> out;
	for (const NotesLine& line : notesLines(shipped().tables, shipped().party, shipped().talk, p, tab))
		out.push_back(line.text);
	return out;
}

const Region& region(const char* name) {
	static std::map<std::string, std::unique_ptr<Region>> loaded;
	std::unique_ptr<Region>& r = loaded[name];
	if (!r) {
		std::vector<std::string> errors;
		std::optional<Region> land = loadRegion(Paths::findDir(CONTENT_DIR "maps", name), shipped().tables, errors);
		REQUIRE(land);
		r = std::make_unique<Region>(std::move(*land));
	}
	return *r;
}

} // namespace

TEST_CASE("party-notes: read only while a conscious member knows letters; what was noted before shows then") {
	Party p = partyWithout();
	noteMix(shipped().tables, p, "empty_bottle", "snowdrop");
	CHECK_FALSE(readsNotes(p));
	CHECK(texts(p, NotesTab::Potions).size() == 2); // noted all the same
	grant(shipped().party, p, 2, "letters");
	CHECK(readsNotes(p));
	p.members[2].conditions.set(static_cast<size_t>(Condition::Unconscious));
	CHECK_FALSE(readsNotes(p));
}

TEST_CASE("party-notes: the quests given and the ones done, with their longer texts; a story turn never") {
	Party p = partyWithout();
	CHECK(texts(p, NotesTab::Quests).empty());
	p.quests["granary_rats"].given = true;
	REQUIRE_FALSE(shipped().party.turns.empty());
	p.quests[shipped().party.turns.front().id] = {true, true, true, "", {}};
	for (int member = 0; member < PARTY_SIZE; member++)
		grant(shipped().party, p, member, "quest_bat_cave");
	const std::vector<NotesLine> lines =
		notesLines(shipped().tables, shipped().party, shipped().talk, p, NotesTab::Quests);
	REQUIRE(lines.size() == 4);
	CHECK(lines[0].text == "Current quests");
	CHECK(lines[0].heading);
	CHECK(lines[1].text == shipped().party.quest("granary_rats")->log);
	CHECK(lines[1].info.contains(shipped().party.quest("granary_rats")->offer));
	CHECK(lines[2].text == "Completed quests");
	CHECK(lines[3].text == shipped().party.award("quest_bat_cave")->text); // once, not four times
	CHECK(lines[3].info.contains(shipped().party.award("quest_bat_cave")->info));
}

TEST_CASE("party-notes: a mix that worked is noted once, whichever way round; no explosion, no unknown pair") {
	const Tables& t = shipped().tables;
	Party p = partyWithout();
	noteMix(t, p, "potion_white", "essence_health");
	noteMix(t, p, "essence_health", "potion_white");
	noteMix(t, p, "snowdrop", "empty_bottle");
	noteMix(t, p, "potion_healing", "potion_mana"); // no such row
	CHECK(
		texts(p, NotesTab::Potions) ==
		std::vector<std::string>{
			"Basic colours",
			t.item("snowdrop")->name + " + " + t.item("empty_bottle")->name + " = " + t.item("potion_white")->name,
			"Normal",
			t.item("essence_health")->name + " + " + t.item("potion_white")->name + " = " +
				t.item("potion_healing")->name
		}
	);

	// Through the inventory: a brew is noted, an explosion is not.
	Party brewing = partyWithout();
	const auto mix = [&](const char* held, const char* under) {
		Character& c = brewing.members[0];
		c.health = c.healthMax = 1000;
		c.inventory = InventoryGrid{};
		REQUIRE(c.inventory.place(Item{.id = under}, 0, 0, {1, 2}));
		ItemPictures pictures(MEDIA_DIR);
		Rng rng(1);
		const HeldItem item{.item = Item{.id = held}, .cells = {1, 1}};
		const DropTarget target{.on = DropOn::Mix, .x = 0, .y = 0};
		return drop(t, shipped().party, brewing, 0, item, target, pictures, rng, 0.0);
	};
	mix("essence_health", "potion_white"); // no Alchemy: it explodes
	CHECK(brewing.notes.mixes.empty());
	mix("snowdrop", "empty_bottle");
	CHECK(brewing.notes.mixes == std::set<std::pair<std::string, std::string>>{{"snowdrop", "empty_bottle"}});
}

TEST_CASE("party-notes: a trainer's line a skill, every rank they teach, a path's rank marked; no ranks, no note") {
	const Tables& t = shipped().tables;
	Party p = partyWithout();
	noteTrainer(p, *t.npc("rimgaile"), shipped().talk.at("rimgaile"), {"Pagirys", TownPart::Middle});
	CHECK(p.notes.trainers.empty());
	noteTrainer(p, *t.npc("visvaldas"), shipped().talk.at("visvaldas"), {"Kernavė", TownPart::West});
	noteTrainer(p, *t.npc("visvaldas"), shipped().talk.at("visvaldas"), {"Medvėgalis", TownPart::North}); // the newer
	noteTrainer(p, *t.npc("kestas"), shipped().talk.at("kestas"), {"Kernavė", TownPart::SouthEast});
	std::string noted;
	for (const std::string& line : texts(p, NotesTab::Trainers))
		noted += line + "\n";
	CHECK(
		noted ==
		"Kęstas: expert Sword, in south-east Kernavė\n"
		"Kęstas: expert Light armour, in south-east Kernavė\n"
		"Kęstas: master Medium armour, in south-east Kernavė\n"
		"Visvaldas: expert, master (Pagan path), grandmaster (Pagan path) Earth magic, in northern Medvėgalis\n"
	);
}

TEST_CASE("party-notes: the place in words") {
	CHECK(placeText({"Kernavė", TownPart::None}) == "in Kernavė");
	CHECK(placeText({"Kernavė", TownPart::Middle}) == "in the middle of Kernavė");
	CHECK(placeText({"Kernavė", TownPart::NorthWest}) == "in north-west Kernavė");
	CHECK(placeText({"Kernavė", TownPart::OffSouthEast}) == "south-east of Kernavė");
	CHECK(placeText({"Kernavė", TownPart::OffNorthWest}) == "north-west of Kernavė");
}

TEST_CASE("party-notes: the parts of a town from its doors, a far house and a cave's mouth aside") {
	Region town;
	for (const auto& [x, z] : {std::pair{100.f, 80.f}, {100.f, 120.f}, {80.f, 100.f}, {120.f, 100.f}, {100.f, 100.f}})
		town.text.doors.push_back({.x = x, .z = z, .screen = "house"});
	CHECK(townPlace(town, "T", 100.f, 80.f) == TrainerNote{"T", TownPart::None}); // too few houses
	town.text.doors.push_back({.x = 101.f, .z = 101.f, .screen = "house"});
	town.text.doors.push_back({.x = 900.f, .z = 900.f, .screen = "far"});
	town.text.doors.push_back({.x = 0.f, .z = 0.f, .map = "cave"});
	CHECK(townPlace(town, "T", 101.f, 99.f).part == TownPart::Middle);
	CHECK(townPlace(town, "T", 100.f, 80.f).part == TownPart::North); // z grows to the south
	CHECK(townPlace(town, "T", 120.f, 100.f).part == TownPart::East);
	CHECK(townPlace(town, "T", 115.f, 115.f).part == TownPart::SouthEast);
	CHECK(townPlace(town, "T", 80.f, 100.f).part == TownPart::West);
	CHECK(townPlace(town, "T", 900.f, 900.f).part == TownPart::OffSouthEast);
	CHECK(townPlace(town, "T", 100.f, -200.f).part == TownPart::OffNorth);
}

TEST_CASE("party-notes: every shipped trainer with a house or a walk stands somewhere a party can be told") {
	size_t placed = 0;
	for (const char* name : {"pagirys", "kernave", "medvegalis", "ritterburg", "belozersk", "vilkakalnis"}) {
		const Region& land = region(name);
		const std::string title = mapTitle(land.text.header, name);
		for (const NpcRow& who : shipped().tables.npcs) {
			const auto words = shipped().talk.find(who.talk);
			if (words == shipped().talk.end() || words->second.ranks.empty())
				continue;
			for (const RegionDoor& d : land.text.doors)
				if (!who.building.empty() && d.screen == who.building) {
					placed++;
					const TrainerNote at = townPlace(land, title, d.x, d.z);
					CHECK(at.part != TownPart::None);
					MESSAGE(who.name << " " << placeText(at));
				}
		}
	}
	CHECK(placed > 30);
}

TEST_CASE("party-notes: the screen's parts on the canvas, above the bar; a long text wraps, a long list scrolls") {
	std::vector<NotesLine> lines = {{.text = "Current quests", .heading = true}, {.text = "one two", .info = "why"}};
	const auto halves = [](const std::string& text, float width) {
		CHECK(width > 40.f);
		const size_t half = text.size() / 2;
		return std::vector<std::string>{text.substr(0, half), text.substr(half)};
	};
	const NotesLayout cut = notesLayout(lines, 0, halves);
	REQUIRE(cut.lines.size() == 4);
	CHECK(cut.lines[2].text + cut.lines[3].text == "one two");
	CHECK(cut.lines[3].more);
	CHECK(cut.lines[3].entry == cut.lines[2].entry);
	CHECK(notesLineAt(cut, cut.lines[3].rect.cx(), cut.lines[3].rect.cy()) == &cut.lines[3]);
	CHECK(notesLineAt(cut, cut.lines[0].rect.cx(), cut.lines[0].rect.cy()) == nullptr);
	std::vector<ui::Rect> parts = {cut.title, cut.close, cut.panel};
	parts.insert(parts.end(), cut.tabs.begin(), cut.tabs.end());
	for (size_t i = 0; i < parts.size(); i++) {
		CHECK(parts[i].within({0.f, ui::SCREEN_BOTTOM, ui::CANVAS_W, ui::CANVAS_H - ui::SCREEN_BOTTOM}));
		for (size_t k = 0; k < i; k++)
			CHECK_FALSE(parts[i].overlaps(parts[k]));
	}
	lines.resize(60, {.text = "x"});
	const NotesLayout all = notesLayout(lines, 999);
	CHECK(all.maxScroll > 0);
	CHECK(all.scroll == all.maxScroll);
	CHECK(all.maxScroll + static_cast<int>(all.lines.size()) == 60);
	for (const NotesLine& line : all.lines)
		CHECK(line.rect.within(all.panel));
}

TEST_CASE("party-notes: saved and loaded; an older save has none; what the tables lost is dropped") {
	const SaveTables tables{shipped().tables, shipped().party, MEDIA_DIR};
	GameState g;
	g.mapDir = CONTENT_DIR "maps/regions/pagirys";
	g.party = partyWithout();
	noteMix(shipped().tables, g.party, "snowdrop", "empty_bottle");
	g.party.notes.trainers["visvaldas"] = {"Medvėgalis", TownPart::OffNorthWest};
	SaveHead head;
	head.map = "pagirys";
	std::vector<std::string> warnings;
	std::string error;
	std::string text = writeSave(g, head);
	const std::unique_ptr<GameState> back = readSave(text, tables, head, warnings, error);
	REQUIRE_MESSAGE(back, error);
	CHECK(warnings.empty());
	CHECK(back->party.notes.mixes == g.party.notes.mixes);
	CHECK(back->party.notes.trainers == g.party.notes.trainers);

	const auto without = [&](const std::string& tag) {
		const size_t at = text.find("\n" + tag + "\t");
		REQUIRE(at != std::string::npos);
		return std::pair{at, text.find('\n', at + 1)};
	};
	std::string lost = text;
	lost.replace(lost.find("visvaldas"), 9, "nobody_id");
	CHECK(readSave(lost, tables, head, warnings, error)->party.notes.trainers.empty());
	CHECK(warnings.size() == 1);
	warnings.clear();
	for (const char* tag : {"note-mix", "note-trainer"}) {
		const auto [from, to] = without(tag);
		text.erase(from, to - from);
	}
	const std::unique_ptr<GameState> old = readSave(text, tables, head, warnings, error);
	REQUIRE(old);
	CHECK(warnings.empty());
	CHECK(old->party.notes.mixes.empty());
	CHECK(old->party.notes.trainers.empty());
}
