// The village's people (plan village-npcs): buildings.tsv and npcs.tsv (an unknown building, a walker without a
// model, the files a row names), the talk files' parse (greeting, pool lines, topics, paragraphs, errors), and the
// shipped people: every door of Pagirys has its building, every named building its people, every person their talk.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/people_row.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

bool anyHas(const std::vector<std::string>& list, const std::string& part) {
	for (const std::string& s : list)
		if (s.find(part) != std::string::npos)
			return true;
	return false;
}

const std::string NPC_HEAD = "id\tname\trole\tinfo\tbuilding\tmodel\tsize\n";

std::vector<BuildingRow> buildings() {
	MapErrors errors("b.tsv");
	return parseBuildings("id\tname\tpicture\nelder\tThe elder's house\thouse\n", errors);
}

Talk talk(const std::string& text, std::vector<std::string>& errors) {
	MapErrors e("t.txt");
	Talk t = parseTalk(text, e);
	errors = e.all();
	return t;
}

} // namespace

TEST_CASE("village-npcs: a person's row: inside a building, or a walker with a model") {
	MapErrors errors("n.tsv");
	const std::vector<NpcRow> rows = parseNpcs(
		NPC_HEAD + "vaidotas\tVaidotas\tthe elder\tThe elder.\telder\t\t\n"
				   "linas\tLinas\ta boy\tA boy.\t\tlinas\t1.35\n",
		buildings(),
		errors
	);
	CHECK(errors.empty());
	REQUIRE(rows.size() == 2);
	CHECK(rows[0].portrait == "vaidotas"); // the defaults: the id
	CHECK(rows[0].talk == "vaidotas");
	CHECK(rows[0].model.empty());
	CHECK(rows[1].building.empty());
	CHECK(rows[1].texture == "linas");
	CHECK(rows[1].size == doctest::Approx(1.35f));
}

TEST_CASE("village-npcs: an unknown building, a walker without a model, an id again") {
	MapErrors errors("n.tsv");
	parseNpcs(
		NPC_HEAD + "a\tA\tx\ty\tsmithy_nowhere\t\t\n"
				   "b\tB\tx\ty\t\t\t\n"
				   "c\tC\tx\ty\telder\t\t\n"
				   "c\tC\tx\ty\telder\t\t\n",
		buildings(),
		errors
	);
	CHECK(anyHas(errors.all(), "n.tsv:2: building: unknown building 'smithy_nowhere'"));
	CHECK(anyHas(errors.all(), "n.tsv:3: model: a walker (no building) needs a model"));
	CHECK(anyHas(errors.all(), "n.tsv:5: id: 'c' again"));
}

TEST_CASE("village-npcs: the files a person names: a portrait, a walker's clips and texture") {
	Tables t;
	t.npcs.push_back({.id = "ghost", .portrait = "no_face", .model = "no_body", .texture = "no_skin", .line = 3});
	std::vector<std::string> missing;
	checkTableFiles(t, "t", MEDIA_DIR, missing);
	CHECK(anyHas(missing, "t/npcs.tsv:3: portrait: no file media/textures/npcs/no_face.png"));
	CHECK(anyHas(missing, "t/npcs.tsv:3: model: no file media/models/villagers/no_body.glb")); // plan skeletal-models
	CHECK(anyHas(missing, "t/npcs.tsv:3: texture: no file media/textures/villagers/no_skin.png"));
}

TEST_CASE("village-npcs: a talk file: the greeting, topics in order, paragraphs, comments") {
	std::vector<std::string> errors;
	const Talk t = talk(
		"# a comment\n"
		"greeting\n"
		"Labas,\n"
		"travellers.\n"
		"\n"
		"topic rats The rats\n"
		"The granary\n"
		"is full.\n"
		"\n"
		"Clear it.\n"
		"topic fort Ąžuolkalnis\n"
		"Empty now.\n",
		errors
	);
	CHECK(errors.empty());
	CHECK(t.greeting == "Labas, travellers.");
	REQUIRE(t.topics.size() == 2);
	CHECK(t.topics[0].id == "rats");
	CHECK(t.topics[0].title == "The rats");
	CHECK(t.topics[0].text == "The granary is full.\nClear it.");
	CHECK(t.topics[1].title == "Ąžuolkalnis");
	CHECK(t.topic("fort") == &t.topics[1]);
	CHECK(t.topic("bats") == nullptr);
	CHECK(t.greet(5) == "Labas, travellers.");
}

TEST_CASE("village-npcs: a pool of lines: the greeting is one of them") {
	std::vector<std::string> errors;
	const Talk t = talk("line\nGood day.\nline\nLooks like rain.\n", errors);
	CHECK(errors.empty());
	REQUIRE(t.lines.size() == 2);
	CHECK(t.greet(0) == "Good day.");
	CHECK(t.greet(3) == "Looks like rain.");
}

TEST_CASE("village-npcs: a talk file's errors name their line") {
	std::vector<std::string> errors;
	talk("Hello.\ngreeting\nHi.\n", errors);
	CHECK(anyHas(errors, "t.txt:1: text before"));
	talk("greeting\nHi.\ntopic rats\nText.\n", errors);
	CHECK(anyHas(errors, "t.txt:3: a topic is 'topic ID TITLE...'"));
	talk("greeting\nHi.\ntopic rats Rats\nA.\ntopic rats Rats\nB.\n", errors);
	CHECK(anyHas(errors, "t.txt:5: topic 'rats' again"));
	talk("greeting\ntopic rats Rats\nA.\n", errors);
	CHECK(anyHas(errors, "t.txt:1: no text under it"));
	talk("greeting Hi\n", errors);
	CHECK(anyHas(errors, "t.txt:1: 'greeting' alone on its line"));
	talk("topic rats Rats\nA.\n", errors);
	CHECK(anyHas(errors, "t.txt: no 'greeting' and no 'line'"));
	talk("greeting\nA.\ngreeting\nB.\n", errors);
	CHECK(anyHas(errors, "t.txt:3: a second 'greeting'"));
}

TEST_CASE("monthly-bounties: a talk file's bounty blocks: three texts of one region, else an error") {
	std::vector<std::string> errors;
	const std::string hello = "greeting\nHello.\n\n";
	const std::string all = hello + "bounty pagirys offer\nThere is {monster}.\n\nbounty pagirys waiting\nStill.\n\n"
									"bounty pagirys done\nDone,\nat last.\n";
	const Talk t = talk(all, errors);
	CHECK(errors.empty());
	CHECK(t.bounty.region == "pagirys");
	CHECK(t.bounty.offer == "There is {monster}.");
	CHECK(t.bounty.done == "Done, at last.");
	for (const char* bad :
		 {"bounty pagirys offer\nOne only.\n",
		  "bounty pagirys\nNo step.\n",
		  "bounty pagirys later\nWhat step?\n",
		  "bounty pagirys offer\nA.\n\nbounty kernave waiting\nB.\n",
		  "bounty pagirys offer\nA.\n\nbounty pagirys offer\nB.\n"}) {
		CAPTURE(bad);
		std::vector<std::string> wrong;
		talk(hello + bad, wrong);
		CHECK_FALSE(wrong.empty());
	}
}

TEST_CASE("village-npcs: the shipped people: every Pagirys door's building, its people, their talk") {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::map<std::string, Talk> all = loadTalk(TALK_DIR, *tables, TABLES_DIR, errors);
	CHECK(errors.empty());
	for (const std::string& e : errors)
		MESSAGE(e);
	const std::optional<Region> pagirys = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
	REQUIRE(pagirys.has_value());
	for (const RegionDoor& door : pagirys->text.doors) {
		if (door.screen.empty())
			continue;
		CAPTURE(door.screen);
		REQUIRE(tables->building(door.screen) != nullptr);
		// The rats' granary: nobody inside; the stable: its coaches instead (plan coach).
		if (door.screen != "granary" && tables->building(door.screen)->coaches.empty())
			CHECK_FALSE(tables->peopleIn(door.screen).empty());
	}
	CHECK(tables->peopleIn("elder").front()->id == "vaidotas");
	for (const NpcRow& n : tables->npcs) {
		CAPTURE(n.id);
		REQUIRE(all.contains(n.talk));
		CHECK_FALSE(all.at(n.talk).greet(0).empty());
	}
	CHECK(all.at("vaidotas").topics.size() >= 2);
	CHECK_FALSE(pagirys->text.walkers.empty()); // plan village-walkers: the street has people too
}

TEST_CASE(
	"duke-castle, duke-stone-castle, kernave-duke: Kernavė's castle on the duke's hill, its hall's door, the steward "
	"and the duke"
) {
	std::vector<std::string> errors;
	const std::optional<Tables> tables = loadTables(TABLES_DIR, errors);
	REQUIRE(tables.has_value());
	const std::optional<Region> kernave = loadRegion(Paths::findDir(CONTENT_DIR "maps", "kernave"), *tables, errors);
	REQUIRE(kernave.has_value());
	CHECK(errors.empty());
	std::map<std::string, int> castle;
	for (const PlacedDecor& d : kernave->text.decor)
		if ((d.x - 218.f) * (d.x - 218.f) + (d.z - 220.f) * (d.z - 220.f) < 18.f * 18.f) // on the duke's hill
			castle[d.id]++;
	CHECK(castle["duke_gate"] == 1);
	CHECK(castle["duke_tower"] == 3);
	CHECK(castle["duke_house"] == 1);
	CHECK(castle["duke_hall"] == 1);
	CHECK(castle["palisade"] >= 12);
	const auto hall = std::ranges::find(kernave->text.doors, std::string("duke_hall"), &RegionDoor::screen);
	REQUIRE(hall != kernave->text.doors.end());
	std::vector<std::string> inside;
	for (const NpcRow* n : tables->peopleIn("duke_hall"))
		inside.push_back(n->id);
	CHECK(inside == std::vector<std::string>{"vytenis", "daugirdas", "mantrimas"});
	CHECK(std::ranges::contains(kernave->text.walkers, std::string("budvydas"), &PlacedWalker::id));
}
