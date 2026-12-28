// The scenario script's parser (plan scenario-runner): the setup and the run, every command's arguments, the errors
// with their line, and docs/testing.md listing every command and field.
#include "../../external/doctest/doctest.h"
#include "../../src/core/scenario_script.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using script::Cmd;
using script::Field;
using script::Op;

namespace {

// The script of `text`, which must parse.
script::Script good(const std::string& text) {
	std::vector<std::string> errors;
	std::optional<script::Script> s = script::parse(text, errors);
	CHECK(errors.empty());
	if (!errors.empty())
		MESSAGE(errors.front());
	REQUIRE(s.has_value());
	return *s;
}

// The first error of `text`, which must not parse.
std::string bad(const std::string& text) {
	std::vector<std::string> errors;
	const std::optional<script::Script> s = script::parse(text, errors);
	CHECK_FALSE(s.has_value());
	REQUIRE_FALSE(errors.empty());
	return errors.front();
}

} // namespace

TEST_CASE("Scenario script: quest ID, a setup line (plan village-quests)") {
	const script::Script s = good("quest bat_cave\nwait 1\n");
	REQUIRE(s.commands.size() == 2);
	CHECK(s.commands[0].cmd == Cmd::Quest);
	CHECK(s.commands[0].word == "bat_cave");
	CHECK(s.setupEnd == 1);
	CHECK(s.commands[0].member == 0);
	CHECK(good("quest bat_cave done\nwait 1\n").commands[0].member == 1); // plan travel-locks
	CHECK(good("quest bat_cave met\nwait 1\n").commands[0].member == 2); // plan promotion-quests
	CHECK(bad("quest bat_cave paid\nwait 1\n").find("ID [met|done]") != std::string::npos);
}

TEST_CASE("Scenario script: forget ID, a setup line (plan foraging-knowledge)") {
	const script::Script s = good("forget foraging\nwait 1\n");
	REQUIRE(s.commands.size() == 2);
	CHECK(s.commands[0].cmd == Cmd::Forget);
	CHECK(s.commands[0].word == "foraging");
	CHECK(s.setupEnd == 1);
}

TEST_CASE("Scenario script: path christian|pagan, a setup line (plan path-choice)") {
	const script::Script s = good("path pagan\nwait 1\n");
	CHECK(s.commands[0].cmd == Cmd::Path);
	CHECK(s.commands[0].word == "pagan");
	CHECK(s.setupEnd == 1);
	CHECK(bad("path dark\nwait 1\n").contains("christian or pagan"));
	CHECK(bad("path\nwait 1\n").contains("christian or pagan"));
}

TEST_CASE("Scenario script: an example of every command, the setup before the run") {
	const script::Script s = good(
		"# a comment line\n"
		"map test-region\n"
		"at 118 222   # a trailing comment\n"
		"entrance south\n"
		"party create\n"
		"give 2 ring_gem+of_might=3\n"
		"skill 1 heavy_armour expert\n"
		"condition 2 poisoned\n"
		"character 4\n"
		"size 800x600\n"
		"face 90\n"
		"look -10\n"
		"\n"
		"wait 30\n"
		"walk forward 2.5\n"
		"turn right 45\n"
		"face 180\n"
		"hold Left 500ms\n"
		"key Escape\n"
		"type Ruta Two\n"
		"click 26 90 right\n"
		"drag 44.5 25 17 35\n"
		"use\n"
		"shot after-door_1\n"
		"expect hp 1 >= 10\n"
		"expect screen == game\n"
		"attack\n"
		"kill\n"
		"respawn\n"
		"expect xp 2 > 0\n"
		"expect npc == vaidotas\n"
		"expect topic != none\n"
	);
	REQUIRE(s.commands.size() == 30);
	CHECK(s.commands[28].field == Field::Npc); // plan village-npcs
	CHECK(s.commands[28].value == "vaidotas");
	CHECK(s.commands[29].field == Field::Topic);
	CHECK(s.commands[24].cmd == Cmd::Attack); // plan monster-combat
	CHECK(s.commands[25].cmd == Cmd::Kill);
	CHECK(s.commands[26].cmd == Cmd::Respawn);
	CHECK(s.commands[27].field == Field::Xp);
	CHECK(s.commands[27].member == 1);
	CHECK(s.setupEnd == 11);
	CHECK(s.commands[6].cmd == Cmd::Condition);
	CHECK(s.commands[6].member == 1);
	std::vector<script::Command> c = s.commands;
	c.erase(c.begin() + 6); // the rest as before
	CHECK(c[0].cmd == Cmd::Map);
	CHECK(c[0].word == "test-region");
	CHECK(c[0].line == 2);
	CHECK(c[1].a == 118.f);
	CHECK(c[1].b == 222.f);
	CHECK(c[1].text == "at 118 222");
	CHECK(c[3].word == "create");
	CHECK(c[4].member == 1);
	CHECK(c[4].words[1] == "ring_gem+of_might=3");
	CHECK(c[5].words == std::vector<std::string>{"1", "heavy_armour", "expert"});
	CHECK(c[6].member == 3);
	CHECK(c[7].a == 800.f);
	CHECK(c[7].b == 600.f);
	CHECK(c[9].a == -10.f);
	CHECK(c[10].ticks == 30);
	CHECK(c[11].word == "forward");
	CHECK(c[11].a == 2.5f);
	CHECK(c[12].word == "right");
	CHECK(c[13].cmd == Cmd::Face); // in the run too
	CHECK(c[14].word == "Left");
	CHECK(c[14].ticks == 32); // 500 ms at 16 ms a tick, rounded up
	CHECK(c[15].word == "Escape");
	CHECK(c[16].word == "Ruta Two");
	CHECK(c[17].right);
	CHECK(c[18].d == 35.f);
	CHECK(c[19].cmd == Cmd::Use);
	CHECK(c[20].word == "after-door_1");
	CHECK(c[21].field == Field::Hp);
	CHECK(c[21].member == 0);
	CHECK(c[21].op == Op::Ge);
	CHECK(c[21].a == 10.f);
	CHECK(c[22].field == Field::Screen);
	CHECK(c[22].value == "game");
}

TEST_CASE("Scenario script: resize and the viewport fields (plan create-screen-resize)") {
	const script::Script s = good("wait 1\nresize 1600x900\nexpect viewport_w == 1600\nexpect viewport_h >= 900\n");
	CHECK(s.commands[1].cmd == Cmd::Resize);
	CHECK(s.commands[1].a == 1600.f);
	CHECK(s.commands[1].b == 900.f);
	CHECK(s.commands[2].field == Field::ViewportW);
	CHECK(s.commands[3].field == Field::ViewportH);
	CHECK(bad("wait 1\nresize 1600\n").starts_with("line 2: resize WxH"));
}

TEST_CASE("Scenario script: mouse DX DY and the mouse_held field (plan free-look-screen-turn)") {
	const script::Script s = good("wait 1\nmouse 200 -50\nexpect mouse_held == 1\n");
	CHECK(s.commands[1].cmd == Cmd::Mouse);
	CHECK(s.commands[1].a == 200.f);
	CHECK(s.commands[1].b == -50.f);
	CHECK(s.commands[2].field == script::Field::MouseHeld);
	CHECK(bad("wait 1\nmouse 200\n").starts_with("line 2: mouse DX DY"));
}

TEST_CASE("Scenario script: wheel X Y N and the talk page fields (plan talk-tiles-fit)") {
	const script::Script s = good("wait 1\nwheel 60 20 -1\nexpect talk_page == 2\nexpect talk_pages > 1\n");
	CHECK(s.commands[1].cmd == Cmd::Wheel);
	CHECK(s.commands[1].a == 60.f);
	CHECK(s.commands[1].b == 20.f);
	CHECK(s.commands[1].c == -1.f);
	CHECK(s.commands[2].field == Field::TalkPage);
	CHECK(s.commands[3].field == Field::TalkPages);
	CHECK(bad("wait 1\nwheel 60 20\n").starts_with("line 2: wheel X Y N"));
	CHECK(bad("wait 1\nwheel 60 20 0\n").starts_with("line 2: wheel X Y N"));
}

TEST_CASE("Scenario script: the talk_scroll field (plan house-text-overflow)") {
	const script::Script s = good("wait 1\nexpect talk_scroll == 1\n");
	CHECK(s.commands[1].field == Field::TalkScroll);
}

TEST_CASE("Scenario script: visited MAP, a setup line (plan magic-master)") {
	CHECK(good("visited kernave\nwait 1\n").setupEnd == 1);
	CHECK(good("visited kernave\nwait 1\n").commands[0].member == 0);
	CHECK(good("visited kernave 729\nwait 1\n").commands[0].member == 729); // plan region-monster-reset
}

TEST_CASE("Scenario script: day N, a setup line, and the weekday field (plan weekdays)") {
	const script::Script s = good("day 3\nwait 1\nexpect weekday == 5\n");
	REQUIRE(s.commands.size() == 3);
	CHECK(s.commands[0].cmd == Cmd::Day);
	CHECK(s.commands[0].a == 3.f);
	CHECK(s.setupEnd == 1);
	CHECK(s.commands[2].field == Field::Weekday);
	CHECK(bad("day 0\n").find("1 or more") != std::string::npos);
}

TEST_CASE("Scenario script: a script of setup only is all setup") {
	const script::Script s = good("map test-north\nface 0\n");
	CHECK(s.setupEnd == 2);
	CHECK(good("").commands.empty());
}

TEST_CASE("Scenario script: the errors name the line and the usage") {
	CHECK(bad("wait 1\nmap test-region\n") == "line 2: map is a setup command: before the first run command");
	CHECK(bad("\n\njump\n") == "line 3: unknown command 'jump'");
	CHECK(bad("walk up 3\n").starts_with("line 1: walk forward|back|left|right M: "));
	CHECK(bad("walk forward 0\n").starts_with("line 1: walk"));
	CHECK(bad("give 5 sword\n").starts_with("line 1: give N ITEM: a character's number"));
	CHECK(bad("party none\n").starts_with("line 1: party default|create|menu"));
	CHECK(bad("size 800\n").starts_with("line 1: size WxH"));
	CHECK(bad("at 1\n").starts_with("line 1: at X Z"));
	CHECK(bad("wait 1.5\n").starts_with("line 1: wait T"));
	CHECK(bad("click 1\n").starts_with("line 1: click"));
	CHECK(bad("shot a/b\n").find("a file name") != std::string::npos);
	CHECK(bad("use now\n").find("no arguments") != std::string::npos);
	CHECK(bad("expect speed == 1\n").find("unknown field 'speed'") != std::string::npos);
	CHECK(bad("expect hp == 1\n").find("hp takes a character's number") != std::string::npos);
	CHECK(bad("expect x ~ 1\n").find("unknown operator '~'") != std::string::npos);
	CHECK(bad("expect map < a\n").find("map is text") != std::string::npos);
	CHECK(bad("expect x == a\n").find("not a number: a") != std::string::npos);
	std::vector<std::string> errors;
	CHECK_FALSE(script::parse("jump\nwait x\nwait 1\n", errors).has_value());
	CHECK(errors.size() == 2); // every bad line, not only the first
}

TEST_CASE("Scenario script: durations and comparisons") {
	CHECK(script::parseDuration("0") == 0);
	CHECK(script::parseDuration("7") == 7);
	CHECK(script::parseDuration("2s") == 125);
	CHECK(script::parseDuration("16ms") == 1);
	CHECK(script::parseDuration("17ms") == 2);
	CHECK_FALSE(script::parseDuration("-1").has_value());
	CHECK_FALSE(script::parseDuration("1.5").has_value());
	CHECK_FALSE(script::parseDuration("s").has_value());
	CHECK(script::compare(1.f, Op::Lt, 2.f));
	CHECK(script::compare(2.f, Op::Le, 2.f));
	CHECK(script::compare(2.f, Op::Eq, 2.f));
	CHECK(script::compare(1.f, Op::Ne, 2.f));
	CHECK(script::compare(2.f, Op::Ge, 2.f));
	CHECK_FALSE(script::compare(2.f, Op::Gt, 2.f));
	CHECK(std::string(script::opName(Op::Ge)) == ">=");
}

TEST_CASE("Scenario script: award N ID, a setup line (plan awards-page)") {
	const script::Script s = good("award 2 quest_bat_cave\nwait 1\n");
	REQUIRE(s.commands.size() == 2);
	CHECK(s.setupEnd == 1);
	CHECK(s.commands[0].cmd == Cmd::Award);
	CHECK(s.commands[0].member == 1);
	CHECK(s.commands[0].words[1] == "quest_bat_cave");
	CHECK(bad("award 5 quest_bat_cave\n").find("a character's number") != std::string::npos);
}

TEST_CASE("scenario-click-tile: tile NAME, blanks in it, none refused") {
	const script::Script s = good("tile Answer the  duke's call # the first\ntile steam\n");
	REQUIRE(s.commands.size() == 2);
	CHECK(s.setupEnd == 0);
	CHECK(s.commands[0].cmd == Cmd::Tile);
	CHECK(s.commands[0].word == "Answer the duke's call");
	CHECK(bad("tile\n") == "line 1: tile NAME: the tile's title or id");
	CHECK(bad("tile herbs\nmap test-region\n").starts_with("line 2: map is a setup command"));
}

TEST_CASE("scenario-click-tile: a tile by its title or a name; a wrong or an ambiguous one lists the tiles") {
	const std::vector<script::Tile> tiles = {
		{"Steam bath for 15", {"steam", "service:steam"}, true, 20.f, 60.f, 10.f, 6.f},
		{"The steam", {"steam", "topic:steam"}, true, 40.f, 60.f, 10.f, 6.f},
		{"More (1/2)", {"more"}, true, 60.f, 60.f, 10.f, 6.f},
		{"Herbs", {"herbs", "topic:herbs"}, false},
	};
	std::string why;
	CHECK(script::findTile(tiles, "steam bath FOR 15", why) == &tiles[0]);
	CHECK(script::findTile(tiles, "topic:steam", why) == &tiles[1]);
	CHECK(script::findTile(tiles, "herbs", why) == &tiles[3]); // on the other page
	CHECK(script::findTile(tiles, "Steam bath", why) == nullptr); // the whole title
	CHECK(
		why == "no tile 'Steam bath'; shown: Steam bath for 15 (steam), The steam (steam), More (1/2) (more); on other "
			   "pages: Herbs (herbs)"
	);
	CHECK(script::findTile(tiles, "steam", why) == nullptr);
	CHECK(why == "2 tiles are 'steam': Steam bath for 15 (service:steam) The steam (topic:steam)");
	CHECK(script::findTile({}, "steam", why) == nullptr);
	CHECK(why == "no tile 'steam'; shown: none");

	CHECK(script::tileAt(tiles, 24.f, 62.f) == &tiles[0]);
	CHECK(script::tileAt(tiles, 26.f, 62.f) == nullptr);
	CHECK(script::tileAt(tiles, 0.f, 0.f) == nullptr); // a tile not shown has no place
}

TEST_CASE("scenario-skip-view: the frames a run draws") {
	const script::ViewFrame idle{.drawnHere = script::VIEW_FIRST_FRAMES, .sinceDrawn = 1};
	CHECK_FALSE(script::viewNeeded(idle));
	const auto with = [&idle](auto change) {
		script::ViewFrame f = idle;
		change(f);
		return script::viewNeeded(f);
	};
	CHECK(with([](script::ViewFrame& f) { f.shot = true; }));
	CHECK(with([](script::ViewFrame& f) { f.picture = true; }));
	CHECK(with([](script::ViewFrame& f) { f.drawnHere = 0; })); // a map just entered
	CHECK(with([](script::ViewFrame& f) { f.sinceDrawn = script::VIEW_EVERY_TICKS; }));
	CHECK_FALSE(with([](script::ViewFrame& f) { f.sun = true; })); // no shot comes
	CHECK_FALSE(with([](script::ViewFrame& f) { f.toShot = 1; })); // no sun in view
	CHECK(with([](script::ViewFrame& f) {
		f.sun = true;
		f.toShot = script::VIEW_GLARE_TICKS;
	}));
}

TEST_CASE("scenario-skip-view: the ticks to the next shot") {
	const script::Script s = good("wait 30\nwalk forward 2\nhold W 10\nshot a\nwait 5\n");
	CHECK(script::ticksToShot(s, 0, -1) == 40);
	CHECK(script::ticksToShot(s, 0, 7) == 17); // under way
	CHECK(script::ticksToShot(s, 1, -1) == 10); // a walk may end at once
	CHECK(script::ticksToShot(s, 3, -1) == 0);
	CHECK(script::ticksToShot(s, 4, -1) == script::NO_SHOT);
}

TEST_CASE("Scenario script: go, to a point, a door, a person or a chest (plan scenario-goto)") {
	const script::Script s = good("go 12.5 40\ngo door elder\ngo npc villager:2\ngo chest nook\n");
	REQUIRE(s.commands.size() == 4);
	CHECK(s.setupEnd == 0);
	CHECK(s.commands[0].cmd == Cmd::Go);
	CHECK(s.commands[0].word.empty());
	CHECK(s.commands[0].a == 12.5f);
	CHECK(s.commands[0].b == 40.f);
	CHECK(s.commands[1].word == "door");
	CHECK(s.commands[1].value == "elder");
	CHECK(s.commands[2].value == "villager:2");
	CHECK(s.commands[3].word == "chest");
	for (const char* line : {"go", "go 12", "go door", "go house elder", "go 1 2 3"}) {
		CAPTURE(line);
		CHECK(bad(line).find("X Z, bounty, or door, npc or chest") != std::string::npos);
	}
}

TEST_CASE("monthly-bounties: bounty MONSTER X Z [killed] in the setup, go bounty in the run, the two fields") {
	const script::Script s = good("bounty wolf 120 88.5\nbounty wolf 1 2 killed\ngo bounty\nexpect bounty == taken\n");
	REQUIRE(s.commands.size() == 4);
	CHECK(s.setupEnd == 2);
	CHECK(s.commands[0].word == "wolf");
	CHECK(s.commands[0].a == 120.f);
	CHECK(s.commands[0].b == 88.5f);
	CHECK(s.commands[0].member == 0);
	CHECK(s.commands[1].member == 1);
	CHECK(s.commands[2].word == "bounty");
	CHECK(s.commands[3].value == "taken");
	for (const char* line : {"bounty wolf", "bounty wolf 1", "bounty wolf 1 2 dead", "bounty 1 2"}) {
		CAPTURE(line);
		CHECK(bad(line).find("MONSTER X Z [killed]") != std::string::npos);
	}
}

TEST_CASE("Scenario script: docs/testing.md lists every command and every field") {
	std::ifstream in("docs/testing.md");
	REQUIRE(in.good());
	std::stringstream text;
	text << in.rdbuf();
	const std::string doc = text.str();
	for (const script::CommandDef& c : script::commandDefs()) {
		INFO(c.name);
		CHECK(doc.find(std::string("| `") + c.name) != std::string::npos);
	}
	for (const script::FieldDef& f : script::fieldDefs()) {
		INFO(f.name);
		CHECK(doc.find(std::string("| `") + f.name + "`") != std::string::npos);
	}
}
