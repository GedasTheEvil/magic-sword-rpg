// Gedgaudas' tent in the hill fort Ąžuolkalnis on the shipped map (plan training-tent): he is there and no longer in
// the elder's house, the way in is free, the tent and what stands before it are clear of the guards' ways; levels and
// two new skills, no rank.
#include "../../external/doctest/doctest.h"
#include "../../src/core/paths.h"
#include "../../src/world/decor_row.h"
#include "../../src/world/people_row.h"
#include "../../src/world/region.h"
#include "../../src/world/tables.h"
#include "../../src/world/talk.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Shipped {
	Tables tables;
	Region region;
	std::map<std::string, Talk> talks;
};

const Shipped& shipped() {
	static const Shipped SHIPPED = [] {
		std::vector<std::string> errors;
		std::optional<Tables> tables = loadTables(CONTENT_DIR "tables/", errors);
		REQUIRE(tables);
		std::optional<Region> region = loadRegion(Paths::findDir(CONTENT_DIR "maps", "pagirys"), *tables, errors);
		REQUIRE(region);
		std::map<std::string, Talk> talks = loadTalk(CONTENT_DIR "talk", *tables, CONTENT_DIR "tables/", errors);
		return Shipped{std::move(*tables), std::move(*region), std::move(talks)};
	}();
	return SHIPPED;
}

// How far (px, pz) is from the way from (ax, az) to (bx, bz).
float offWay(float px, float pz, float ax, float az, float bx, float bz) {
	const float dx = bx - ax, dz = bz - az;
	const float t = std::clamp(((px - ax) * dx + (pz - az) * dz) / (dx * dx + dz * dz), 0.f, 1.f);
	return std::hypot(px - ax - t * dx, pz - az - t * dz);
}

} // namespace

TEST_CASE("training-tent: Gedgaudas alone in his tent, Vaidotas alone in the elder's house, who says where he is") {
	const Tables& t = shipped().tables;
	const auto inTent = t.peopleIn("training_tent"), atElder = t.peopleIn("elder");
	REQUIRE(inTent.size() == 1);
	CHECK(inTent.front()->id == "gedgaudas");
	REQUIRE(atElder.size() == 1);
	CHECK(atElder.front()->id == "vaidotas");
	const Talk& elder = shipped().talks.at("vaidotas");
	CHECK(elder.greeting.find("Gedgaudas") != std::string::npos);
	CHECK(elder.greeting.find("hill fort") != std::string::npos);
	const Talk& master = shipped().talks.at("gedgaudas");
	CHECK(master.trains == 10);
	// A training yard's two new skills (the user, 2026-12-28); no knowledge, and no rank under the same roof.
	CHECK(master.teaches.empty());
	REQUIRE(master.skills.size() == 2);
	CHECK(master.skills[0].skill == Skill::Armsmaster);
	CHECK(master.skills[1].skill == Skill::Bodybuilding);
	CHECK(master.ranks.empty());
}

TEST_CASE("training-tent: the door is at the tent's front, looking to the fort's middle; the guards' ways stay free") {
	const RegionText& text = shipped().region.text;
	const auto tent = std::ranges::find(text.decor, "training_tent", &PlacedDecor::id);
	REQUIRE(tent != text.decor.end());
	const auto door = std::ranges::find(text.doors, "training_tent", &RegionDoor::screen);
	REQUIRE(door != text.doors.end());
	const float yaw = tent->yawDeg * 3.14159265f / 180.f;
	const float half = shipped().tables.decorRow("training_tent")->box.boxes.at(0).halfZ;
	CHECK(std::hypot(door->x - tent->x - std::sin(yaw) * half, door->z - tent->z - std::cos(yaw) * half) < 0.2f);
	CHECK(std::hypot(door->x - 110.f, door->z - 110.f) < std::hypot(tent->x - 110.f, tent->z - 110.f));
	for (const PlacedDecor& d : text.decor) {
		if (d.id != "training_tent" && d.id != "practice_post" && d.id != "spear_rack" && d.id != "bench")
			continue;
		CAPTURE(d.id);
		const float round = d.id == "training_tent" ? 4.f : 1.5f; // half its corner to corner
		CHECK(offWay(d.x, d.z, 112.f, 112.f, 118.5f, 122.5f) > round + 1.f); // Skomantas' (fort_guards_test walks it)
		CHECK(offWay(d.x, d.z, 106.f, 109.f, 95.6f, 108.f) > round + 1.f); // Vykintas' arrows
		if (d.id != "training_tent")
			CHECK(std::hypot(d.x - door->x, d.z - door->z) > round + 0.7f); // the way in
	}
}
