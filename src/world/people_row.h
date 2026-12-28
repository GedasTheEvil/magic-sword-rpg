#ifndef PEOPLE_ROW_H
#define PEOPLE_ROW_H

#include <cstdint>
#include <string>
#include <vector>

// A row of buildings.tsv and of npcs.tsv (plan village-npcs; tables.h loads them).

// A ride a stable sells (plan coach): to the door of the building `stable` in `region` (its directory in
// content/maps/).
struct CoachRoute {
	std::string region, stable;
	int days = 1;
	int gold = 0; // the party's fare
	std::string needs; // the quest that opens it once done (plan travel-locks); empty: open
	std::uint8_t weekdays = 0; // the days it runs (plan coach-schedules): bit N is weekdayOf's N
	[[nodiscard]] bool runsOn(int weekday) const { return (weekdays >> weekday & 1) != 0; }
};

// A building screen behind a door (`door X Z screen ID`, design.md Links): its name and what shows before anyone is
// picked (MM's building screens).
struct BuildingRow {
	std::string id, name;
	std::string text; // with nobody inside, what shows instead of "Nobody seems to be home" (the granary's); or empty
	std::string picture; // its inside (plan building-screen): media/textures/interiors/<picture>.png
	std::vector<CoachRoute> coaches; // `coach`: REGION STABLE DAYS GOLD WEEKDAYS, several apart by `;`
	int cure = 0; // the herb woman's price to cure the party's ills (plan party-conditions); 0: not offered
	int heal = 0, donate = 0; // a church's or temple's prices in gold (plan church-temple); 0: not offered
	int steam = 0; // a bathhouse's price for the party's steam bath (plan pirtis); 0: not offered
	int line = 0;
};

// A person of the world (plans village-npcs, village-walkers): inside a building (its screen shows them) or walking
// a region (`walker ID X Z ...` in region.map: a model).
struct NpcRow {
	std::string id, name; // name: "Vaidotas"
	std::string role; // what they are, under the name: "the elder"
	std::string info; // who they are: a right-click on their talk portrait
	std::string portrait; // media/textures/npcs/<portrait>.png; default: the id
	std::string building; // a buildings.tsv row; empty: a walker
	// `moves` BUILDING QUEST (plan fort-steward): once the quest is done they live in that building; empty: they stay.
	std::string movesTo, movesOnce;
	std::string talk; // content/talk/<talk>.txt (talk.h); default: the id
	std::string model; // a walker's: media/models/villagers/<model>.glb (walk and idle); empty: inside only
	std::string texture; // media/textures/villagers/<texture>.png; default: the model's
	float size = 1.75f; // a walker's height, metres (the model is drawn unit size, then scaled)
	float facingDeg = 0.f; // turns the model to look forward (as monsters.tsv's)
	float speed = 1.2f; // a walker's pace, metres a second
	std::string fights; // the monsters.tsv row a walker fights as once attacked (plan village-guards)
	// The tongues they speak (plan languages; knowledge.tsv rows): the party talks with them while a conscious member
	// knows one. Default: Baltic, the land's.
	std::vector<std::string> speaks{"baltic"};
	int line = 0;
};

#endif
